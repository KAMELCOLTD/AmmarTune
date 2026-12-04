#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout AmmarTuneAudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "correction", 1 }, "Correction",
                 NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "vibrato", 1 }, "Vibrato",
                 NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "retune", 1 }, "Retune Speed",
                 NormalisableRange<float> (1.0f, 400.0f, 0.1f, 0.4f), 29.0f));

    StringArray roots { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "root", 1 }, "Root Note", roots, 2));

    StringArray names;
    for (auto& m : Maqams::all())
        names.add (String::fromUTF8 (m.name));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "maqam", 1 }, "Maqam", names, 4));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "refhz", 1 }, "Reference A4",
                 NormalisableRange<float> (415.0f, 466.0f, 0.1f), 440.0f));

    AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& x : p) layout.add (std::move (x));
    return layout;
}

AmmarTuneAudioProcessor::AmmarTuneAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pCorr   = apvts.getRawParameterValue ("correction");
    pVib    = apvts.getRawParameterValue ("vibrato");
    pRetune = apvts.getRawParameterValue ("retune");
    pRoot   = apvts.getRawParameterValue ("root");
    pMaqam  = apvts.getRawParameterValue ("maqam");
    pRef    = apvts.getRawParameterValue ("refhz");
    dprime.assign (1100, 1.0f);
}

bool AmmarTuneAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != l.getMainInputChannelSet()) return false;
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AmmarTuneAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const int window = (int) (0.030 * sr);
    shifter[0].prepare (window);
    shifter[1].prepare (window);
    setLatencySamples (window / 2);
    ring.fill (0.0f);
    wr = hopCount = 0;
    targetRatio = ratioSmoothed = 1.0f;
    wasVoiced = false;
}

bool AmmarTuneAudioProcessor::detectPitch (float& f0)
{
    const int W = 1024;
    const int tauMin = juce::jmax (2, (int) (sr / 1000.0));
    const int tauMax = juce::jmin (W, (int) (sr / 70.0));
    const float* x = frame.data() + (kN - W - tauMax);

    float e = 0.0f;
    for (int j = 0; j < W; ++j) e += x[j] * x[j];
    if (e / (float) W < 1.0e-5f) return false;

    float running = 0.0f;
    dprime[0] = 1.0f;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        float sum = 0.0f;
        for (int j = 0; j < W; ++j)
        {
            const float d = x[j] - x[j + tau];
            sum += d * d;
        }
        running += sum;
        dprime[(size_t) tau] = running > 0.0f ? sum * (float) tau / running : 1.0f;
    }

    int tau = -1;
    for (int t = tauMin; t < tauMax; ++t)
    {
        if (dprime[(size_t) t] < 0.15f)
        {
            while (t + 1 < tauMax && dprime[(size_t) t + 1] < dprime[(size_t) t]) ++t;
            tau = t;
            break;
        }
    }
    if (tau < 2) return false;

    const float s0 = dprime[(size_t) tau - 1], s1 = dprime[(size_t) tau], s2 = dprime[(size_t) tau + 1];
    const float denom = 2.0f * (2.0f * s1 - s2 - s0);
    const float better = (float) tau + (denom != 0.0f ? (s2 - s0) / denom : 0.0f);
    f0 = (float) sr / better;
    return f0 > 70.0f && f0 < 1000.0f;
}

float AmmarTuneAudioProcessor::snapMidi (float midi, int root, const std::vector<int>& scale) const
{
    const float q = midi * 2.0f;
    const float rel = q - (float) (root * 2);
    const float base = std::floor (rel / 24.0f) * 24.0f;
    float best = rel, bestDist = 1.0e9f;
    for (int oct = -24; oct <= 24; oct += 24)
        for (int s : scale)
        {
            const float cand = base + (float) (oct + s);
            const float dist = std::fabs (cand - rel);
            if (dist < bestDist) { bestDist = dist; best = cand; }
        }
    return (best + (float) (root * 2)) * 0.5f;
}

void AmmarTuneAudioProcessor::analyse (float corr, float vib, int root, float refA, const std::vector<int>& scale)
{
    for (int i = 0; i < kN; ++i)
        frame[(size_t) i] = ring[(size_t) ((wr + i) % kN)];

    float f0 = 0.0f;
    if (detectPitch (f0))
    {
        const float midi = 69.0f + 12.0f * std::log2 (f0 / refA);
        if (! wasVoiced || std::fabs (midi - slowMidi) > 1.5f) slowMidi = midi;
        else slowMidi += 0.1f * (midi - slowMidi);
        wasVoiced = true;

        const float target = snapMidi (slowMidi, root, scale);
        const float desired = target + vib * (midi - slowMidi);
        const float shift = juce::jlimit (-3.0f, 3.0f, (desired - midi) * corr);
        targetRatio = std::pow (2.0f, shift / 12.0f);
        gaugeCents.store (juce::jlimit (-100.0f, 100.0f, -shift * 100.0f));
        gaugeTargetMidi.store (target);
    }
    else
    {
        wasVoiced = false;
        targetRatio = 1.0f;
        gaugeCents.store (0.0f);
        gaugeTargetMidi.store (-1.0f);
    }
}

void AmmarTuneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();
    if (numCh == 0) return;

    const float corr = pCorr->load() / 100.0f;
    const float vib = pVib->load() / 100.0f;
    const float retuneMs = pRetune->load();
    const int root = (int) pRoot->load();
    const float refA = pRef->load();
    const auto& all = Maqams::all();
    const int mi = juce::jlimit (0, (int) all.size() - 1, (int) pMaqam->load());
    const auto& scale = all[(size_t) mi].steps;

    const float coef = 1.0f - std::exp (-1.0f / (0.001f * retuneMs * (float) sr));

    float* data[2] = { buffer.getWritePointer (0), numCh > 1 ? buffer.getWritePointer (1) : nullptr };

    for (int i = 0; i < n; ++i)
    {
        float mono = data[0][i];
        if (numCh > 1) mono = 0.5f * (mono + data[1][i]);

        ring[(size_t) wr] = mono;
        wr = (wr + 1) % kN;
        if (++hopCount >= kHop)
        {
            hopCount = 0;
            analyse (corr, vib, root, refA, scale);
        }

        ratioSmoothed += coef * (targetRatio - ratioSmoothed);

        for (int ch = 0; ch < numCh; ++ch)
            data[ch][i] = shifter[ch].process (data[ch][i], ratioSmoothed);
    }
}

juce::AudioProcessorEditor* AmmarTuneAudioProcessor::createEditor()
{
    return new AmmarTuneAudioProcessorEditor (*this);
}

void AmmarTuneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AmmarTuneAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AmmarTuneAudioProcessor();
}

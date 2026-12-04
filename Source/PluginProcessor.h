#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>
#include "Maqams.h"
#include "PitchShifter.h"

class AmmarTuneAudioProcessor : public juce::AudioProcessor
{
public:
    AmmarTuneAudioProcessor();
    ~AmmarTuneAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Ammar Tune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> gaugeCents { 0.0f };
    std::atomic<float> gaugeTargetMidi { -1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void analyse (float corr, float vib, int root, float refA, const std::vector<int>& scale);
    bool detectPitch (float& f0);
    float snapMidi (float midi, int root, const std::vector<int>& scale) const;

    std::atomic<float> *pCorr = nullptr, *pVib = nullptr, *pRetune = nullptr,
                       *pRoot = nullptr, *pMaqam = nullptr, *pRef = nullptr;

    double sr = 44100.0;
    static constexpr int kN = 2048;
    static constexpr int kHop = 512;
    std::array<float, kN> ring {};
    std::array<float, kN> frame {};
    std::vector<float> dprime;
    int wr = 0, hopCount = 0;

    PitchShifter shifter[2];
    float targetRatio = 1.0f, ratioSmoothed = 1.0f, slowMidi = 60.0f;
    bool wasVoiced = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmmarTuneAudioProcessor)
};

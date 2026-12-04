#include "PluginEditor.h"

namespace
{
    const juce::Colour kBg    (0xff120d1a);
    const juce::Colour kPanel (0xff1c1626);
    const juce::Colour kGold  (0xffe6b450);
    const juce::Colour kTeal  (0xff2dd4bf);
    const juce::Colour kText  (0xfff3eefa);
    const juce::Colour kMuted (0xff7c708f);
    const char* kNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
}

AmmarTuneAudioProcessorEditor::AmmarTuneAudioProcessorEditor (AmmarTuneAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    auto knob = [this] (juce::Slider& s, juce::Colour c)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
        s.setColour (juce::Slider::rotarySliderFillColourId, c);
        addAndMakeVisible (s);
    };
    knob (correction, kGold);
    knob (vibrato, kTeal);
    knob (retune, kTeal);

    refHz.setSliderStyle (juce::Slider::LinearBar);
    refHz.setTextValueSuffix (" Hz");
    refHz.setColour (juce::Slider::trackColourId, kPanel);
    refHz.setColour (juce::Slider::backgroundColourId, kPanel);
    refHz.setColour (juce::Slider::textBoxTextColourId, kText);
    addAndMakeVisible (refHz);

    for (auto* c : { &root, &maqam })
    {
        c->setColour (juce::ComboBox::backgroundColourId, kPanel);
        c->setColour (juce::ComboBox::textColourId, kText);
        c->setColour (juce::ComboBox::outlineColourId, kPanel);
        c->setColour (juce::ComboBox::arrowColourId, kGold);
        addAndMakeVisible (*c);
    }

    aCorr   = std::make_unique<SA> (proc.apvts, "correction", correction);
    aVib    = std::make_unique<SA> (proc.apvts, "vibrato", vibrato);
    aRetune = std::make_unique<SA> (proc.apvts, "retune", retune);
    aRef    = std::make_unique<SA> (proc.apvts, "refhz", refHz);
    aRoot   = std::make_unique<CA> (proc.apvts, "root", root);
    aMaqam  = std::make_unique<CA> (proc.apvts, "maqam", maqam);

    setSize (380, 540);
    startTimerHz (30);
}

AmmarTuneAudioProcessorEditor::~AmmarTuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AmmarTuneAudioProcessorEditor::resized()
{
    correction.setBounds (44, 278, 72, 72);
    vibrato.setBounds (166, 290, 48, 48);
    retune.setBounds (266, 290, 48, 48);
    maqam.setBounds (12, 408, 356, 30);
    root.setBounds (12, 448, 168, 30);
    refHz.setBounds (190, 448, 178, 30);
}

void AmmarTuneAudioProcessorEditor::timerCallback()
{
    needle += 0.3f * (proc.gaugeCents.load() - needle);
    repaint();
}

void AmmarTuneAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);

    // logo
    g.setColour (kTeal);
    g.drawEllipse (13.0f, 13.0f, 50.0f, 50.0f, 2.0f);
    g.setColour (kGold);
    g.fillEllipse (18.0f, 18.0f, 40.0f, 40.0f);
    g.setColour (kBg);
    g.setFont (26.0f);
    g.drawText (juce::String::fromUTF8 ("ع"), 18, 18, 40, 40, juce::Justification::centred);
    g.setColour (kTeal);
    g.drawLine (62.0f, 30.0f, 62.0f, 46.0f, 2.5f);
    g.drawLine (67.0f, 24.0f, 67.0f, 52.0f, 2.5f);
    g.drawLine (72.0f, 33.0f, 72.0f, 43.0f, 2.5f);
    g.setColour (kGold);
    g.setFont (22.0f);
    g.drawText (juce::String::fromUTF8 ("عمار تون"), 92, 14, 200, 28, juce::Justification::left);
    g.setColour (kTeal);
    g.setFont (11.0f);
    g.drawText ("AMMAR TUNE", 92, 42, 200, 14, juce::Justification::left);

    // gauge
    const float cx = 190.0f, cy = 175.0f, r = 90.0f, half = juce::MathConstants<float>::halfPi;
    const juce::PathStrokeType st (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path track, centre;
    track.addCentredArc (cx, cy, r, r, 0.0f, -half, half, true);
    centre.addCentredArc (cx, cy, r, r, 0.0f, -half / 6.0f, half / 6.0f, true);
    g.setColour (juce::Colour (0xff2a2236));
    g.strokePath (track, st);
    g.setColour (kTeal);
    g.strokePath (centre, st);

    const float a = juce::jlimit (-100.0f, 100.0f, needle) / 100.0f * half;
    g.setColour (kGold);
    g.drawLine (cx + 40.0f * std::sin (a), cy - 40.0f * std::cos (a),
                cx + 84.0f * std::sin (a), cy - 84.0f * std::cos (a), 3.0f);
    g.fillEllipse (cx + 40.0f * std::sin (a) - 5.0f, cy - 40.0f * std::cos (a) - 5.0f, 10.0f, 10.0f);

    g.setColour (kMuted);
    g.setFont (11.0f);
    g.drawText ("-100", 64, 186, 40, 14, juce::Justification::centred);
    g.drawText ("+100", 276, 186, 40, 14, juce::Justification::centred);
    g.drawText ("0", 170, 66, 40, 14, juce::Justification::centred);

    const float tm = proc.gaugeTargetMidi.load();
    juce::String note = "--";
    if (tm >= 0.0f)
    {
        const int q = (int) std::lround (tm * 2.0f);
        note = juce::String (kNames[((q / 2) % 12 + 12) % 12]) + (q % 2 != 0 ? "+" : "");
    }
    g.setColour (kText);
    g.setFont (30.0f);
    g.drawText (note, 140, 194, 100, 34, juce::Justification::centred);
    g.setColour (kTeal);
    g.setFont (12.0f);
    g.drawText (juce::String (juce::roundToInt (needle)) + " cents", 140, 226, 100, 16, juce::Justification::centred);

    // knobs panel
    g.setColour (kPanel);
    g.fillRoundedRectangle (12.0f, 248.0f, 356.0f, 132.0f, 14.0f);
    g.setColour (juce::Colour (0xffc9bfd9));
    g.setFont (12.0f);
    g.drawText ("Correction", 20, 256, 120, 16, juce::Justification::centred);
    g.drawText ("Vibrato", 130, 256, 120, 16, juce::Justification::centred);
    g.drawText ("Retune speed", 230, 256, 120, 16, juce::Justification::centred);
    g.setFont (13.0f);
    g.setColour (kGold);
    g.drawText (juce::String (correction.getValue(), 1) + " %", 20, 356, 120, 18, juce::Justification::centred);
    g.setColour (kText);
    g.drawText (juce::String (vibrato.getValue(), 1) + " %", 130, 356, 120, 18, juce::Justification::centred);
    g.setColour (kTeal);
    g.drawText (juce::String (retune.getValue(), 0) + " ms", 230, 356, 120, 18, juce::Justification::centred);

    g.setColour (kMuted);
    g.setFont (11.0f);
    g.drawText ("Maqam", 12, 390, 100, 14, juce::Justification::left);

    // quarter-tone strip
    const auto& all = Maqams::all();
    const int mi = juce::jlimit (0, (int) all.size() - 1, maqam.getSelectedItemIndex());
    const int rt = juce::jmax (0, root.getSelectedItemIndex());
    bool on[24] = {};
    for (int s : all[(size_t) mi].steps) on[s % 24] = true;

    for (int i = 0; i < 24; ++i)
    {
        const float x = 12.0f + 14.8f * (float) i;
        g.setColour (on[i] ? kGold : kPanel);
        g.fillRoundedRectangle (x, 490.0f, 12.5f, 28.0f, 2.0f);
        if (on[i] && i % 2 == 0)
        {
            g.setColour (juce::Colour (0xffa79bb8));
            g.setFont (11.0f);
            g.drawText (kNames[(rt + i / 2) % 12], (int) x - 8, 520, 28, 14, juce::Justification::centred);
        }
    }
}

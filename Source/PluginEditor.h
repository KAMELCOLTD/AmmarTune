#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AmmarLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) / 2.0f;
        const auto c = b.getCentre();

        g.setColour (juce::Colour (0xff120d1a));
        g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);

        const float a = start + pos * (end - start);
        const juce::PathStrokeType st (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        juce::Path track;
        track.addCentredArc (c.x, c.y, r, r, 0.0f, start, end, true);
        g.setColour (juce::Colour (0xff2a2236));
        g.strokePath (track, st);

        juce::Path val;
        val.addCentredArc (c.x, c.y, r, r, 0.0f, start, a, true);
        g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
        g.strokePath (val, st);

        g.setColour (juce::Colour (0xfff3eefa));
        g.drawLine (c.x, c.y, c.x + (r - 6.0f) * std::sin (a), c.y - (r - 6.0f) * std::cos (a), 3.0f);
    }
};

class AmmarTuneAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AmmarTuneAudioProcessorEditor (AmmarTuneAudioProcessor&);
    ~AmmarTuneAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    AmmarTuneAudioProcessor& proc;
    AmmarLookAndFeel laf;
    juce::Slider correction, vibrato, retune, refHz;
    juce::ComboBox root, maqam;
    float needle = 0.0f;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SA> aCorr, aVib, aRetune, aRef;
    std::unique_ptr<CA> aRoot, aMaqam;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmmarTuneAudioProcessorEditor)
};

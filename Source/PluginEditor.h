#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class TuningMeter : public juce::Component
{
public:
    // Called from UI timer with latest pitch values
    void update(float detected, float target);
    void paint(juce::Graphics&) override;

private:
    float detectedHz = 0.0f;
    float targetHz   = 0.0f;

    static juce::String noteNameFromHz(float hz);
    static float        hzToCents(float detected, float target);
};

class PerfectAutotuneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                            private juce::Timer
{
public:
    explicit PerfectAutotuneAudioProcessorEditor(PerfectAutotuneAudioProcessor&);
    ~PerfectAutotuneAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    PerfectAutotuneAudioProcessor& audioProcessor;

    TuningMeter tuningMeter;

    // Knobs
    juce::Slider retuneSpeedKnob;
    juce::Slider thresholdKnob;
    juce::Slider mixKnob;

    // Selectors
    juce::ComboBox keySelector;
    juce::ComboBox scaleSelector;

    // Toggle
    juce::ToggleButton formantButton { "Formant" };

    // APVTS attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> retuneSpeedAtt;
    std::unique_ptr<SliderAttachment> thresholdAtt;
    std::unique_ptr<SliderAttachment> mixAtt;
    std::unique_ptr<ComboAttachment>  keyAtt;
    std::unique_ptr<ComboAttachment>  scaleAtt;
    std::unique_ptr<ButtonAttachment> formantAtt;

    // Helpers
    void setupKnob(juce::Slider& s, const juce::String& tooltip);
    static void drawLabel(juce::Graphics& g, const juce::String& text,
                          juce::Rectangle<int> area);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PerfectAutotuneAudioProcessorEditor)
};

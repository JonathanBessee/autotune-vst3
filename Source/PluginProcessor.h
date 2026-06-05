#pragma once
#include <JuceHeader.h>
#include <atomic>
#include "PitchDetector.h"
#include "PitchCorrector.h"
#include "ScaleQuantizer.h"

class PerfectAutotuneAudioProcessor : public juce::AudioProcessor
{
public:
    PerfectAutotuneAudioProcessor();
    ~PerfectAutotuneAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    // Read by the UI timer — written from audio thread, safe as atomics
    std::atomic<float> lastDetectedPitch { 0.0f };
    std::atomic<float> lastTargetPitch   { 0.0f };

private:
    PitchDetector  pitchDetector;
    PitchCorrector pitchCorrector;
    ScaleQuantizer scaleQuantizer;

    // Pre-allocated dry buffer — avoids heap allocation in the audio thread
    juce::AudioBuffer<float> dryBuffer;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PerfectAutotuneAudioProcessor)
};

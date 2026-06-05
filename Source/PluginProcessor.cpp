#include "PluginProcessor.h"
#include "PluginEditor.h"

PerfectAutotuneAudioProcessor::PerfectAutotuneAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input",  juce::AudioChannelSet::mono(), true)
                         .withOutput("Output", juce::AudioChannelSet::mono(), true)),
      parameters(*this, nullptr, "Parameters", createParameterLayout())
{
}

PerfectAutotuneAudioProcessor::~PerfectAutotuneAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout
PerfectAutotuneAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "key", "Key", 0, 11, 0));                              // 0=C … 11=B

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "scale", "Scale", 0, 2, 0));                           // 0=Major 1=Minor 2=Chromatic

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "retuneSpeed", "Retune Speed", 0.0f, 200.0f, 50.0f)); // ms

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "formantCorrection", "Formant Correction", true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "threshold", "Threshold", -60.0f, 0.0f, -30.0f));     // dBFS

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "mix", "Mix", 0.0f, 1.0f, 1.0f));                     // 0=dry 1=wet

    return { params.begin(), params.end() };
}

void PerfectAutotuneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    pitchDetector.prepare(sampleRate, samplesPerBlock);
    pitchCorrector.prepare(sampleRate, samplesPerBlock);
    setLatencySamples(pitchCorrector.getLatencySamples());
    dryBuffer.setSize(1, samplesPerBlock, false, true, false);
}

void PerfectAutotuneAudioProcessor::releaseResources()
{
    pitchCorrector.reset();
}

void PerfectAutotuneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto* retuneSpeed = parameters.getRawParameterValue("retuneSpeed");
    auto* key         = parameters.getRawParameterValue("key");
    auto* scale       = parameters.getRawParameterValue("scale");
    auto* threshold   = parameters.getRawParameterValue("threshold");
    auto* mix         = parameters.getRawParameterValue("mix");

    const int numSamples = buffer.getNumSamples();

    // Copy dry signal into pre-allocated buffer (no heap allocation)
    dryBuffer.copyFrom(0, 0, buffer, 0, 0, numSamples);

    // 1. Detect pitch (YIN)
    float detectedPitch = pitchDetector.detectPitch(
        buffer.getReadPointer(0), numSamples, *threshold);

    // 2. Quantize to scale
    float targetPitch = scaleQuantizer.quantize(
        detectedPitch, static_cast<int>(*key), static_cast<int>(*scale));

    // Expose to UI (atomic, safe cross-thread)
    lastDetectedPitch.store(detectedPitch);
    lastTargetPitch.store(targetPitch);

    // 3. Pitch correction (in-place on buffer ch0)
    pitchCorrector.process(buffer, detectedPitch, targetPitch, *retuneSpeed);

    // 4. Wet/dry blend on ch0
    const float wetGain = *mix;
    const float dryGain = 1.0f - wetGain;
    auto* wet = buffer.getWritePointer(0);
    auto* dry = dryBuffer.getReadPointer(0);
    for (int i = 0; i < numSamples; ++i)
        wet[i] = wetGain * wet[i] + dryGain * dry[i];

    // 5. Copy mono to all other channels
    for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom(ch, 0, buffer, 0, 0, numSamples);
}

void PerfectAutotuneAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void PerfectAutotuneAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* PerfectAutotuneAudioProcessor::createEditor()
{
    return new PerfectAutotuneAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PerfectAutotuneAudioProcessor();
}

#pragma once
#include <JuceHeader.h>
#include <rubberband/RubberBandLiveShifter.h>

// Real-time pitch correction using RubberBand's RubberBandLiveShifter.
// Unlike RubberBandStretcher, the LiveShifter has fixed latency and always
// outputs exactly the same number of samples as input — no available() check needed.
class PitchCorrector
{
public:
    ~PitchCorrector();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void process(juce::AudioBuffer<float>& buffer,
                 float detectedPitch,
                 float targetPitch,
                 float retuneSpeedMs);

    // Reports inherent latency to the host (FL Studio PDC compensation)
    int getLatencySamples() const;

private:
    double sampleRate   = 44100.0;
    int    blockSize    = 512;
    float  currentRatio = 1.0f;

    std::unique_ptr<RubberBand::RubberBandLiveShifter> shifter;
    int rbBlockSize = 0;
    std::vector<float> inputBuf;
    std::vector<float> outputBuf;
};

#include "PitchCorrector.h"
#include <rubberband/RubberBandLiveShifter.h>

PitchCorrector::~PitchCorrector() = default;

void PitchCorrector::prepare(double sr, int block)
{
    sampleRate   = sr;
    blockSize    = block;
    currentRatio = 1.0f;

    shifter = std::make_unique<RubberBand::RubberBandLiveShifter>(
        static_cast<size_t>(sr),
        1,  // mono
        RubberBand::RubberBandLiveShifter::OptionFormantPreserved
    );

    rbBlockSize = static_cast<int>(shifter->getBlockSize());

    // Allocate internal buffers sized to the RubberBand block size
    inputBuf.resize(rbBlockSize, 0.0f);
    outputBuf.resize(rbBlockSize, 0.0f);
}

void PitchCorrector::reset()
{
    if (shifter) shifter->reset();
    currentRatio = 1.0f;
}

int PitchCorrector::getLatencySamples() const
{
    if (!shifter) return 0;
    return static_cast<int>(shifter->getStartDelay());
}

void PitchCorrector::process(juce::AudioBuffer<float>& buffer,
                              float detectedPitch,
                              float targetPitch,
                              float retuneSpeedMs)
{
    if (!shifter)
        return;

    // If no pitch detected, use ratio 1.0 (transparent).
    // We still feed audio through the shifter every block to keep it primed —
    // skipping blocks causes the startup delay to replay as silence.
    float desiredRatio = (detectedPitch > 0.0f && targetPitch > 0.0f)
                         ? targetPitch / detectedPitch
                         : 1.0f;
    float smoothingCoeff = (retuneSpeedMs > 0.0f)
        ? std::exp(-1.0f / (retuneSpeedMs * 0.001f * static_cast<float>(sampleRate) / rbBlockSize))
        : 0.0f;
    currentRatio = smoothingCoeff * currentRatio + (1.0f - smoothingCoeff) * desiredRatio;
    shifter->setPitchScale(currentRatio);

    // Process in chunks of rbBlockSize — RubberBandLiveShifter requires fixed block size
    const float* inPtr  = buffer.getReadPointer(0);
    float*       outPtr = buffer.getWritePointer(0);
    int remaining = buffer.getNumSamples();
    int offset    = 0;

    while (remaining > 0)
    {
        int chunk = std::min(remaining, rbBlockSize);

        // Copy chunk into fixed-size input buffer (zero-pad if chunk < rbBlockSize)
        std::copy(inPtr + offset, inPtr + offset + chunk, inputBuf.data());
        if (chunk < rbBlockSize)
            std::fill(inputBuf.data() + chunk, inputBuf.data() + rbBlockSize, 0.0f);

        const float* inBufPtr  = inputBuf.data();
        float*       outBufPtr = outputBuf.data();
        shifter->shift(&inBufPtr, &outBufPtr);

        std::copy(outputBuf.data(), outputBuf.data() + chunk, outPtr + offset);

        offset    += chunk;
        remaining -= chunk;
    }
}

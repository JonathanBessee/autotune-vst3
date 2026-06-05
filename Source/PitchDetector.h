#pragma once
#include <JuceHeader.h>

// Detects the fundamental frequency (F0) of an audio signal using the YIN algorithm.
// Reference: de Cheveigné & Kawahara (2002) - http://audition.ens.fr/adc/pdf/2002_JASA_YIN.pdf
// Works on monophonic signals only.
class PitchDetector
{
public:
    void prepare(double sampleRate, int blockSize);

    // Returns detected pitch in Hz, or 0.0f if no pitch detected / below threshold.
    float detectPitch(const float* samples, int numSamples, float thresholdDb);

private:
    double sampleRate = 44100.0;

    // YIN: difference function d(tau)
    void computeDifference(const float* samples, int numSamples, std::vector<float>& d);

    // YIN: cumulative mean normalized difference
    void computeCMND(std::vector<float>& d);

    // YIN: find first valley below threshold
    int findPeriod(const std::vector<float>& cmnd, float yinThreshold = 0.15f);

    // YIN: parabolic interpolation for fractional period
    float parabolicInterpolation(const std::vector<float>& cmnd, int tau);

    std::vector<float> yinBuffer;
};

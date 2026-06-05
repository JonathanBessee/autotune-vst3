#include "PitchDetector.h"

void PitchDetector::prepare(double sr, int blockSize)
{
    sampleRate = sr;
    yinBuffer.resize(blockSize / 2, 0.0f);
}

float PitchDetector::detectPitch(const float* samples, int numSamples, float thresholdDb)
{
    // Skip processing if signal is below noise threshold
    float rms = 0.0f;
    for (int i = 0; i < numSamples; ++i)
        rms += samples[i] * samples[i];
    rms = std::sqrt(rms / numSamples);

    float thresholdLinear = std::pow(10.0f, thresholdDb / 20.0f);
    if (rms < thresholdLinear)
        return 0.0f;

    int halfLen = numSamples / 2;
    if ((int)yinBuffer.size() < halfLen)
        yinBuffer.resize(halfLen);

    // Step 1 & 2: difference function + CMND
    computeDifference(samples, numSamples, yinBuffer);
    computeCMND(yinBuffer);

    // Step 3: find period
    int tau = findPeriod(yinBuffer);
    if (tau <= 0)
        return 0.0f;

    // Step 4: parabolic interpolation for precision
    float refinedTau = parabolicInterpolation(yinBuffer, tau);

    float pitch = static_cast<float>(sampleRate / refinedTau);

    // Clamp to human vocal range (80 Hz – 1050 Hz).
    // Outside this range YIN is likely tracking a harmonic or noise.
    if (pitch < 80.0f || pitch > 1050.0f)
        return 0.0f;

    return pitch;
}

void PitchDetector::computeDifference(const float* x, int N, std::vector<float>& d)
{
    int W = N / 2;
    d[0] = 0.0f;
    for (int tau = 1; tau < W; ++tau)
    {
        d[tau] = 0.0f;
        for (int j = 0; j < W; ++j)
        {
            float diff = x[j] - x[j + tau];
            d[tau] += diff * diff;
        }
    }
}

void PitchDetector::computeCMND(std::vector<float>& d)
{
    int W = static_cast<int>(d.size());
    d[0] = 1.0f;
    float runningSum = 0.0f;
    for (int tau = 1; tau < W; ++tau)
    {
        runningSum += d[tau];
        if (runningSum == 0.0f)
            d[tau] = 1.0f;
        else
            d[tau] *= tau / runningSum;
    }
}

int PitchDetector::findPeriod(const std::vector<float>& d, float yinThreshold)
{
    int W = static_cast<int>(d.size());
    for (int tau = 2; tau < W - 1; ++tau)
    {
        if (d[tau] < yinThreshold && d[tau] < d[tau + 1])
            return tau;
    }
    // No valley found: return global minimum
    return static_cast<int>(std::min_element(d.begin() + 2, d.end()) - d.begin());
}

float PitchDetector::parabolicInterpolation(const std::vector<float>& d, int tau)
{
    int W = static_cast<int>(d.size());
    if (tau <= 0 || tau >= W - 1)
        return static_cast<float>(tau);

    float s0 = d[tau - 1];
    float s1 = d[tau];
    float s2 = d[tau + 1];
    float denom = 2.0f * (2.0f * s1 - s0 - s2);
    if (std::abs(denom) < 1e-7f)
        return static_cast<float>(tau);

    return tau + (s2 - s0) / denom;
}

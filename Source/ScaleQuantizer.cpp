#include "ScaleQuantizer.h"
#include <cmath>
#include <limits>

// Semitone patterns (relative to root note, one octave)
static const int majorIntervals[]  = { 0, 2, 4, 5, 7, 9, 11 };  // W W H W W W H
static const int minorIntervals[]  = { 0, 2, 3, 5, 7, 8, 10 };  // natural minor
static const int chromaticIntervals[] = { 0,1,2,3,4,5,6,7,8,9,10,11 };

const int* ScaleQuantizer::getScaleIntervals(int scale, int& outCount)
{
    switch (scale)
    {
        case 0: outCount = 7;  return majorIntervals;
        case 1: outCount = 7;  return minorIntervals;
        default: outCount = 12; return chromaticIntervals;
    }
}

float ScaleQuantizer::hzToMidi(float hz)
{
    // A4 = 440 Hz = MIDI 69
    return 69.0f + 12.0f * std::log2(hz / 440.0f);
}

float ScaleQuantizer::midiToHz(float midi)
{
    return 440.0f * std::pow(2.0f, (midi - 69.0f) / 12.0f);
}

float ScaleQuantizer::quantize(float detectedHz, int key, int scale) const
{
    if (detectedHz <= 0.0f)
        return detectedHz;

    float midiNote = hzToMidi(detectedHz);

    int intervalCount;
    const int* intervals = getScaleIntervals(scale, intervalCount);

    // Find nearest scale note across all octaves
    float bestMidi    = midiNote;
    float bestDistance = std::numeric_limits<float>::max();

    // Search within a ±2 octave window
    int noteMidi = static_cast<int>(std::round(midiNote));
    for (int octave = -2; octave <= 2; ++octave)
    {
        for (int i = 0; i < intervalCount; ++i)
        {
            float candidate = key + intervals[i] + octave * 12.0f;
            // Align candidate to the right octave region
            while (candidate < noteMidi - 6) candidate += 12.0f;
            while (candidate > noteMidi + 6) candidate -= 12.0f;

            float dist = std::abs(midiNote - candidate);
            if (dist < bestDistance)
            {
                bestDistance = dist;
                bestMidi     = candidate;
            }
        }
    }

    return midiToHz(bestMidi);
}

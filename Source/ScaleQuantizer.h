#pragma once

// Quantizes a detected frequency to the nearest note in a given musical scale and key.
class ScaleQuantizer
{
public:
    // scale: 0 = Major, 1 = Minor (natural), 2 = Chromatic
    // key:   0 = C, 1 = C#, 2 = D, ..., 11 = B
    // Returns the target frequency the pitch should be corrected to.
    float quantize(float detectedHz, int key, int scale) const;

private:
    // Returns the set of semitone offsets for a given scale type
    static const int* getScaleIntervals(int scale, int& outCount);

    // Converts Hz to MIDI note number (fractional)
    static float hzToMidi(float hz);

    // Converts MIDI note number to Hz
    static float midiToHz(float midi);
};

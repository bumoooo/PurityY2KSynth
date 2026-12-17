#pragma once

#include <array>

namespace y2k
{
/** One factory patch. Values are in real units (same as the parameter ranges). */
struct FactoryPreset
{
    const char* name;
    int   wave1, wave2;        // 0 Sine, 1 Triangle, 2 Saw, 3 Square, 4 Bell FM
    int   oct2;                // -2..+2
    float detune, mix;         // cents, 0..1
    bool  mono;
    float glide;               // seconds
    float attack, decay, sustain, release;
    float cutoff, resonance, filterEnv;
    float chorus;
    float delayMs, delayFb, delayMix;
    float reverbSize, reverbMix;
    float level;
};

inline constexpr int kNumFactoryPresets = 20;

const std::array<FactoryPreset, kNumFactoryPresets>& getFactoryPresets();
} // namespace y2k

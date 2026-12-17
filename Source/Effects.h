#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace y2k
{
//==============================================================================
// Lush stereo chorus: two modulated taps per side with decorrelated LFOs (wide, shimmery Y2K sound).
class StereoChorus
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = 1;
        while ((double) size < sr * 0.1) size <<= 1;
        mask = size - 1;
        buffer.assign ((size_t) size, 0.0f);
        writePos = 0;
        lfoPhase = 0.0;
        mix.reset (sr, 0.03);
        mix.setCurrentAndTargetValue (0.0f);
    }

    void setMix (float m) noexcept { mix.setTargetValue (m); }

    void process (float* l, float* r, int n) noexcept
    {
        const double rate = 0.55 / sampleRate;                // Hz -> phase/sample
        const float base  = (float) (0.014 * sampleRate);     // 14 ms centre delay
        const float depth = (float) (0.0045 * sampleRate);    // +/- 4.5 ms sweep

        for (int i = 0; i < n; ++i)
        {
            const float inL = l[i], inR = r[i];
            buffer[(size_t) writePos] = 0.5f * (inL + inR);

            const float twoPi = juce::MathConstants<float>::twoPi;
            const float p = (float) lfoPhase;
            const float dL1 = base          + depth * std::sin (twoPi * p);
            const float dL2 = base * 1.35f  + depth * std::sin (twoPi * (p * 1.31f + 0.33f));
            const float dR1 = base          + depth * std::sin (twoPi * (p + 0.5f));
            const float dR2 = base * 1.35f  + depth * std::sin (twoPi * (p * 1.31f + 0.83f));

            const float wetL = 0.5f * (tap (dL1) + tap (dL2));
            const float wetR = 0.5f * (tap (dR1) + tap (dR2));

            const float m = mix.getNextValue();
            const float comp = 1.0f / (1.0f + 0.5f * m);
            l[i] = (inL + wetL * m * 1.2f) * comp;
            r[i] = (inR + wetR * m * 1.2f) * comp;

            writePos = (writePos + 1) & mask;
            lfoPhase += rate;
            if (lfoPhase >= 1.0) lfoPhase -= 1.0;
        }
    }

private:
    float tap (float delaySamples) const noexcept
    {
        float rp = (float) writePos - delaySamples;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const float fr = rp - (float) i0;
        return buffer[(size_t) (i0 & mask)] * (1.0f - fr) + buffer[(size_t) ((i0 + 1) & mask)] * fr;
    }

    double sampleRate = 44100.0;
    std::vector<float> buffer;
    int size = 1, mask = 0, writePos = 0;
    double lfoPhase = 0.0;
    juce::SmoothedValue<float> mix;
};

//==============================================================================
// Stereo ping-pong delay with darkened feedback.
class StereoDelay
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = 1;
        while ((double) size < sr * 1.2) size <<= 1;
        mask = size - 1;
        bufL.assign ((size_t) size, 0.0f);
        bufR.assign ((size_t) size, 0.0f);
        writePos = 0;
        lpL = lpR = 0.0f;
        timeMs.reset (sr, 0.08);   timeMs.setCurrentAndTargetValue (375.0f);
        feedback.reset (sr, 0.03); feedback.setCurrentAndTargetValue (0.0f);
        mix.reset (sr, 0.03);      mix.setCurrentAndTargetValue (0.0f);
    }

    void setParams (float timeInMs, float fb, float m) noexcept
    {
        timeMs.setTargetValue (juce::jlimit (1.0f, 1000.0f, timeInMs));
        feedback.setTargetValue (juce::jlimit (0.0f, 0.95f, fb));
        mix.setTargetValue (m);
    }

    void process (float* l, float* r, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const float d = timeMs.getNextValue() * 0.001f * (float) sampleRate;
            const float fb = feedback.getNextValue();
            const float m = mix.getNextValue();

            const float inL = l[i], inR = r[i];
            const float dl = tap (bufL, d);
            const float dr = tap (bufR, d);

            lpL += (dl - lpL) * 0.45f;   // dark, tape-ish repeats
            lpR += (dr - lpR) * 0.45f;

            // ping-pong: left echo feeds the right line and vice versa
            bufL[(size_t) writePos] = 0.5f * (inL + inR) + lpR * fb;
            bufR[(size_t) writePos] = lpL * fb;

            l[i] = inL + dl * m;
            r[i] = inR + dr * m;

            writePos = (writePos + 1) & mask;
        }
    }

private:
    float tap (const std::vector<float>& b, float delaySamples) const noexcept
    {
        float rp = (float) writePos - delaySamples;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const float fr = rp - (float) i0;
        return b[(size_t) (i0 & mask)] * (1.0f - fr) + b[(size_t) ((i0 + 1) & mask)] * fr;
    }

    double sampleRate = 44100.0;
    std::vector<float> bufL, bufR;
    int size = 1, mask = 0, writePos = 0;
    float lpL = 0.0f, lpR = 0.0f;
    juce::SmoothedValue<float> timeMs, feedback, mix;
};

//==============================================================================
// Freeverb-based reverb, run 100 % wet on a copy so we control the dry/wet blend ourselves.
class SimpleReverb
{
public:
    void prepare (double sr)
    {
        reverb.setSampleRate (sr);
        reverb.reset();
        mix.reset (sr, 0.03);
        mix.setCurrentAndTargetValue (0.0f);
        lastSize = -1.0f;
    }

    void setParams (float size, float m) noexcept
    {
        mix.setTargetValue (m);
        if (std::abs (size - lastSize) > 1.0e-4f)
        {
            lastSize = size;
            juce::Reverb::Parameters p;
            p.roomSize = size;
            p.damping  = 0.45f;
            p.wetLevel = 1.0f / 3.0f;   // JUCE scales wet by 3 -> unity
            p.dryLevel = 0.0f;
            p.width    = 1.0f;
            p.freezeMode = 0.0f;
            reverb.setParameters (p);
        }
    }

    void process (float* l, float* r, int n) noexcept
    {
        int done = 0;
        while (done < n)
        {
            const int chunk = std::min (n - done, (int) wetL.size());
            std::copy (l + done, l + done + chunk, wetL.begin());
            std::copy (r + done, r + done + chunk, wetR.begin());
            reverb.processStereo (wetL.data(), wetR.data(), chunk);

            for (int i = 0; i < chunk; ++i)
            {
                const float m = mix.getNextValue();
                l[done + i] += wetL[(size_t) i] * m * 1.6f;
                r[done + i] += wetR[(size_t) i] * m * 1.6f;
            }
            done += chunk;
        }
    }

private:
    juce::Reverb reverb;
    juce::SmoothedValue<float> mix;
    std::array<float, 1024> wetL {}, wetR {};
    float lastSize = -1.0f;
};
} // namespace y2k

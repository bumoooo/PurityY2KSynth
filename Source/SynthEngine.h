#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

namespace y2k
{
constexpr int kNumVoices = 16;

enum Wave { Sine = 0, Triangle, Saw, Square, Bell };

// Snapshot of every parameter the voices need, read once per audio block.
struct SynthParams
{
    int   wave1 = Saw, wave2 = Triangle, oct2 = 0;   // oct2 in octaves (-2..+2)
    float detuneCents = 0.0f, mix = 0.3f;
    bool  mono = false;
    float glide = 0.0f;
    float attack = 0.005f, decay = 0.4f, sustain = 0.7f, release = 0.5f;
    float cutoff = 6000.0f, resonance = 0.15f, filterEnv = 0.0f;
};

//==============================================================================
// One oscillator: band-limited (PolyBLEP) saw/square, naive triangle, sine and a 2-op FM "bell".
class Oscillator
{
public:
    void reset() noexcept { phase = 0.0; phaseMod = 0.0; fmTime = 0.0f; }

    float tick (int wave, double freq, double sampleRate) noexcept
    {
        const auto dt = freq / sampleRate;
        float out = 0.0f;

        switch (wave)
        {
            case Sine:
                out = std::sin ((float) (juce::MathConstants<double>::twoPi * phase));
                break;

            case Triangle:
                out = (float) (4.0 * std::abs (phase - 0.5) - 1.0);
                break;

            case Saw:
                out = (float) (2.0 * phase - 1.0) - polyBlep (phase, dt);
                break;

            case Square:
            {
                auto p2 = phase + 0.5;
                if (p2 >= 1.0) p2 -= 1.0;
                out = (phase < 0.5 ? 1.0f : -1.0f) + polyBlep (phase, dt) - polyBlep (p2, dt);
                break;
            }

            case Bell:
            default:
            {
                // Classic DX-style bell: 1 : 3.5 ratio, modulation index decays quickly -> bright strike, pure tail.
                fmTime += (float) (1.0 / sampleRate);
                const float index = 0.8f + 4.5f * std::exp (-fmTime * 4.0f);
                const float mod = std::sin ((float) (juce::MathConstants<double>::twoPi * phaseMod));
                out = std::sin ((float) (juce::MathConstants<double>::twoPi * phase) + index * mod);
                phaseMod += dt * 3.5;
                if (phaseMod >= 1.0) phaseMod -= 1.0;
                break;
            }
        }

        phase += dt;
        if (phase >= 1.0) phase -= 1.0;
        return out;
    }

private:
    static float polyBlep (double t, double dt) noexcept
    {
        if (t < dt)         { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt)   { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }

    double phase = 0.0, phaseMod = 0.0;
    float  fmTime = 0.0f;
};

//==============================================================================
// Zero-delay-feedback (TPT) state-variable low-pass.
class LowPass
{
public:
    void reset() noexcept { ic1 = ic2 = 0.0f; }

    float process (float x, float cutoffHz, float resonance, double sampleRate) noexcept
    {
        const float fc = juce::jlimit (20.0f, (float) (sampleRate * 0.45), cutoffHz);
        const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sampleRate);
        const float k = 2.0f - 1.92f * juce::jlimit (0.0f, 1.0f, resonance);   // damping: 2 (flat) .. 0.08 (Q~12)

        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v2;
    }

private:
    float ic1 = 0.0f, ic2 = 0.0f;
};

//==============================================================================
class Voice
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        adsr.setSampleRate (sr);
        cutoffSmoothed.reset (sr, 0.01);
        cutoffSmoothed.setCurrentAndTargetValue (6000.0f);
        kill();
    }

    void kill() noexcept
    {
        adsr.reset();
        osc1.reset(); osc2.reset(); filter.reset();
        noteNumber = -1; sustained = false; gate = false;
    }

    bool isActive() const noexcept   { return adsr.isActive(); }
    bool isGateOn() const noexcept   { return gate; }
    int  getNote()  const noexcept   { return noteNumber; }
    uint32_t getAge() const noexcept { return age; }
    bool isSustained() const noexcept { return sustained; }
    void setSustained (bool s) noexcept { sustained = s; }

    /** Start a note. If `retrigger` is false the envelope and oscillator phases keep running (legato). */
    void noteOn (int note, float vel, bool retrigger, bool glideFromCurrent, uint32_t newAge) noexcept
    {
        const double target = juce::MidiMessage::getMidiNoteInHertz (note);
        if (! glideFromCurrent || currentFreq <= 0.0)
            currentFreq = target;
        targetFreq = target;
        noteNumber = note;
        velocity = vel;
        age = newAge;
        sustained = false;
        gate = true;

        if (retrigger)
        {
            osc1.reset(); osc2.reset();
            adsr.noteOn();
        }
    }

    void changePitch (int note, float vel) noexcept
    {
        targetFreq = juce::MidiMessage::getMidiNoteInHertz (note);
        noteNumber = note;
        velocity = vel;
        sustained = false;
    }

    void noteOff() noexcept
    {
        gate = false;
        sustained = false;
        adsr.noteOff();
    }

    void setEnvelope (const SynthParams& p)
    {
        adsr.setParameters ({ p.attack, p.decay, p.sustain, p.release });
    }

    /** Adds this voice's audio into `out` (mono). */
    void render (float* out, int numSamples, const SynthParams& p, float bendRatio) noexcept
    {
        if (! adsr.isActive())
            return;

        const float octRatio    = std::pow (2.0f, (float) p.oct2);
        const float detuneRatio = std::pow (2.0f, p.detuneCents / 1200.0f);

        const double glideCoef = p.glide > 0.0005f ? 1.0 - std::exp (-1.0 / (p.glide * 0.35 * sampleRate)) : 1.0;

        cutoffSmoothed.setTargetValue (p.cutoff);
        const float envOctaves = p.filterEnv * 5.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            currentFreq += (targetFreq - currentFreq) * glideCoef;
            const double f = currentFreq * bendRatio;

            const float s1 = osc1.tick (p.wave1, f, sampleRate);
            const float s2 = osc2.tick (p.wave2, f * octRatio * detuneRatio, sampleRate);
            float s = s1 * (1.0f - p.mix) + s2 * p.mix;

            const float env = adsr.getNextSample();
            const float baseCut = cutoffSmoothed.getNextValue();
            const float fc = baseCut * std::exp2 (envOctaves * env);

            s = filter.process (s, fc, p.resonance, sampleRate);
            out[i] += s * env * (0.15f + 0.85f * velocity) * 0.35f;
        }
    }

private:
    double sampleRate = 44100.0;
    Oscillator osc1, osc2;
    LowPass filter;
    juce::ADSR adsr;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> cutoffSmoothed;

    double currentFreq = 0.0, targetFreq = 0.0;
    float velocity = 0.0f;
    int noteNumber = -1;
    bool gate = false, sustained = false;
    uint32_t age = 0;
};

//==============================================================================
// 16-voice polyphonic engine with a Mono/Legato mode (last-note priority, glide, no envelope retrigger).
class SynthEngine
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        for (auto& v : voices) v.prepare (sr);
        allNotesOff (true);
    }

    void handleMidi (const juce::MidiMessage& m, const SynthParams& p)
    {
        if (m.isNoteOn())                 noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
        else if (m.isNoteOff())           noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff (m.isAllSoundOff());
        else if (m.isPitchWheel())        pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isSustainPedalOn())    sustainDown = true;
        else if (m.isSustainPedalOff())   releaseSustain();
    }

    void setMono (bool shouldBeMono)
    {
        if (shouldBeMono != monoMode)
        {
            monoMode = shouldBeMono;
            allNotesOff (false);
        }
    }

    void render (float* out, int numSamples, const SynthParams& p)
    {
        const float bendRatio = std::pow (2.0f, pitchBend * 2.0f / 12.0f);   // +/- 2 semitones
        for (auto& v : voices)
        {
            v.setEnvelope (p);
            v.render (out, numSamples, p, bendRatio);
        }
    }

    int getActiveVoiceCount() const noexcept
    {
        int n = 0;
        for (auto& v : voices) n += v.isActive() ? 1 : 0;
        return n;
    }

private:
    void noteOn (int note, float vel, const SynthParams& p)
    {
        ++ageCounter;

        if (monoMode)
        {
            auto& v = voices[0];
            removeFromStack (note);
            stack[(size_t) stackSize++] = note;

            const bool legato = v.isActive() && v.isGateOn();
            if (legato)
                v.changePitch (note, vel);                                    // glide, keep the envelope running
            else
                v.noteOn (note, vel, true, p.glide > 0.0005f && v.isActive(), ageCounter);
            return;
        }

        // Polyphonic: reuse a voice already playing this note, else a free one, else steal.
        Voice* target = nullptr;
        for (auto& v : voices)
            if (v.getNote() == note && v.isActive()) { target = &v; break; }

        if (target == nullptr)
            for (auto& v : voices)
                if (! v.isActive()) { target = &v; break; }

        if (target == nullptr)   // steal: prefer released voices, then the oldest
        {
            for (auto& v : voices)
                if (! v.isGateOn() && (target == nullptr || v.getAge() < target->getAge())) target = &v;
            if (target == nullptr)
                for (auto& v : voices)
                    if (target == nullptr || v.getAge() < target->getAge()) target = &v;
        }

        target->noteOn (note, vel, true, false, ageCounter);
    }

    void noteOff (int note)
    {
        if (monoMode)
        {
            const bool wasTop = stackSize > 0 && stack[(size_t) (stackSize - 1)] == note;
            removeFromStack (note);
            auto& v = voices[0];
            if (stackSize > 0)
            {
                if (wasTop && v.isActive())
                    v.changePitch (stack[(size_t) (stackSize - 1)], 0.8f);   // back to the previous held note
            }
            else if (sustainDown)
                v.setSustained (true);
            else
                v.noteOff();
            return;
        }

        for (auto& v : voices)
            if (v.getNote() == note && v.isGateOn())
            {
                if (sustainDown) v.setSustained (true);
                else             v.noteOff();
            }
    }

    void releaseSustain()
    {
        sustainDown = false;
        for (auto& v : voices)
            if (v.isSustained()) v.noteOff();
    }

    void allNotesOff (bool immediate)
    {
        stackSize = 0;
        sustainDown = false;
        for (auto& v : voices)
        {
            if (immediate) v.kill();
            else if (v.isActive()) v.noteOff();
        }
    }

    void removeFromStack (int note)
    {
        int w = 0;
        for (int i = 0; i < stackSize; ++i)
            if (stack[(size_t) i] != note) stack[(size_t) w++] = stack[(size_t) i];
        stackSize = w;
    }

    std::array<Voice, kNumVoices> voices;
    std::array<int, 256> stack {};
    int stackSize = 0;
    bool monoMode = false, sustainDown = false;
    float pitchBend = 0.0f;
    uint32_t ageCounter = 0;
    double sampleRate = 44100.0;
};
} // namespace y2k

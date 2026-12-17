#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace y2k
{
namespace id
{
    inline constexpr const char* osc1Wave   = "osc1Wave";
    inline constexpr const char* osc2Wave   = "osc2Wave";
    inline constexpr const char* osc2Oct    = "osc2Oct";
    inline constexpr const char* osc2Detune = "osc2Detune";
    inline constexpr const char* oscMix     = "oscMix";
    inline constexpr const char* mono       = "mono";
    inline constexpr const char* glide      = "glide";
    inline constexpr const char* attack     = "attack";
    inline constexpr const char* decay      = "decay";
    inline constexpr const char* sustain    = "sustain";
    inline constexpr const char* release    = "release";
    inline constexpr const char* cutoff     = "cutoff";
    inline constexpr const char* resonance  = "resonance";
    inline constexpr const char* filterEnv  = "filterEnv";
    inline constexpr const char* chorusMix  = "chorusMix";
    inline constexpr const char* delayTime  = "delayTime";
    inline constexpr const char* delayFb    = "delayFb";
    inline constexpr const char* delayMix   = "delayMix";
    inline constexpr const char* reverbSize = "reverbSize";
    inline constexpr const char* reverbMix  = "reverbMix";
    inline constexpr const char* level      = "level";
}

inline const juce::StringArray& waveNames()
{
    static const juce::StringArray names { "Sine", "Triangle", "Saw", "Square", "Bell FM" };
    return names;
}

inline const juce::StringArray& octaveNames()
{
    static const juce::StringArray names { "-2 Oct", "-1 Oct", "0", "+1 Oct", "+2 Oct" };
    return names;
}

// Number formatting helpers (used for knob read-outs and host automation display)
namespace fmt
{
    inline juce::String hz (float v, int)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    }
    inline float hzFromText (const juce::String& t)
    {
        auto v = t.getFloatValue();
        return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
    }
    inline juce::String ms (float v, int)    { return juce::String (juce::roundToInt (v)) + " ms"; }
    inline juce::String sec (float v, int)
    {
        return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
    }
    inline float secFromText (const juce::String& t)
    {
        auto v = t.getFloatValue();
        return t.containsIgnoreCase ("ms") ? v / 1000.0f : v;
    }
    inline juce::String pct (float v, int)  { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
    inline float pctFromText (const juce::String& t) { return t.getFloatValue() / 100.0f; }
    inline juce::String cents (float v, int)
    {
        return (v > 0.0f ? "+" : "") + juce::String (juce::roundToInt (v)) + " ct";
    }
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    using F = AudioParameterFloat;
    using FA = AudioParameterFloatAttributes;

    constexpr int ver = 1;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // --- Oscillators ---------------------------------------------------------------------
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id::osc1Wave, ver }, "Osc 1 Wave", waveNames(), 2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id::osc2Wave, ver }, "Osc 2 Wave", waveNames(), 1));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id::osc2Oct,  ver }, "Osc 2 Octave", octaveNames(), 2));
    layout.add (std::make_unique<F> (ParameterID { id::osc2Detune, ver }, "Osc 2 Detune",
                                     NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 7.0f,
                                     FA().withStringFromValueFunction (fmt::cents)));
    layout.add (std::make_unique<F> (ParameterID { id::oscMix, ver }, "Osc Balance",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));

    // --- Voice ---------------------------------------------------------------------------
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { id::mono, ver }, "Mono / Legato", false));
    layout.add (std::make_unique<F> (ParameterID { id::glide, ver }, "Glide",
                                     NormalisableRange<float> (0.0f, 2.0f, 0.001f, 0.4f), 0.0f,
                                     FA().withStringFromValueFunction (fmt::sec).withValueFromStringFunction (fmt::secFromText)));

    // --- Amp envelope --------------------------------------------------------------------
    layout.add (std::make_unique<F> (ParameterID { id::attack, ver }, "Attack",
                                     NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.3f), 0.005f,
                                     FA().withStringFromValueFunction (fmt::sec).withValueFromStringFunction (fmt::secFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::decay, ver }, "Decay",
                                     NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.3f), 0.4f,
                                     FA().withStringFromValueFunction (fmt::sec).withValueFromStringFunction (fmt::secFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::sustain, ver }, "Sustain",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::release, ver }, "Release",
                                     NormalisableRange<float> (0.005f, 8.0f, 0.001f, 0.3f), 0.5f,
                                     FA().withStringFromValueFunction (fmt::sec).withValueFromStringFunction (fmt::secFromText)));

    // --- Filter --------------------------------------------------------------------------
    layout.add (std::make_unique<F> (ParameterID { id::cutoff, ver }, "Cutoff",
                                     NormalisableRange<float> (20.0f, 20000.0f, 0.1f, 0.3f), 6000.0f,
                                     FA().withStringFromValueFunction (fmt::hz).withValueFromStringFunction (fmt::hzFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::resonance, ver }, "Resonance",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.15f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::filterEnv, ver }, "Filter Env",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));

    // --- Effects -------------------------------------------------------------------------
    layout.add (std::make_unique<F> (ParameterID { id::chorusMix, ver }, "Chorus Mix",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::delayTime, ver }, "Delay Time",
                                     NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.5f), 375.0f,
                                     FA().withStringFromValueFunction (fmt::ms)));
    layout.add (std::make_unique<F> (ParameterID { id::delayFb, ver }, "Delay Feedback",
                                     NormalisableRange<float> (0.0f, 0.95f, 0.001f), 0.35f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::delayMix, ver }, "Delay Mix",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::reverbSize, ver }, "Reverb Size",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));
    layout.add (std::make_unique<F> (ParameterID { id::reverbMix, ver }, "Reverb Mix",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.25f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));

    // --- Master --------------------------------------------------------------------------
    layout.add (std::make_unique<F> (ParameterID { id::level, ver }, "Master",
                                     NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.8f,
                                     FA().withStringFromValueFunction (fmt::pct).withValueFromStringFunction (fmt::pctFromText)));

    return layout;
}
} // namespace y2k

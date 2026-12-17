#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>

#include "Effects.h"
#include "Parameters.h"
#include "Presets.h"
#include "SynthEngine.h"

class PurityY2KProcessor : public juce::AudioProcessor
{
public:
    PurityY2KProcessor();
    ~PurityY2KProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PurityY2KSynth"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override    { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Presets (call these from the message thread)
    void loadFactoryPreset (int index);
    bool exportPresetToFile (const juce::File& file);
    bool importPresetFromFile (const juce::File& file, juce::String& errorMessage);

    juce::String getCurrentPresetName() const;
    int getCurrentFactoryIndex() const;   // -1 when the active patch is not a factory preset

    /** Fires whenever the active preset (name) changes - the editor listens to refresh its LCD. */
    juce::ChangeBroadcaster presetBroadcaster;

    juce::AudioProcessorValueTreeState apvts;

private:
    void setCurrentPreset (const juce::String& name, int factoryIndex);
    void setParameterReal (const char* paramId, float realValue);
    void resetAllParametersToDefault();
    y2k::SynthParams readParams() const;

    y2k::SynthEngine engine;
    y2k::StereoChorus chorus;
    y2k::StereoDelay  delay;
    y2k::SimpleReverb reverb;

    juce::AudioBuffer<float> voiceBuffer;
    double currentSampleRate = 44100.0;

    mutable juce::CriticalSection presetLock;
    juce::String presetName { "Plugg Bell" };
    int presetIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PurityY2KProcessor)
};

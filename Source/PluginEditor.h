#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "Y2KLookAndFeel.h"

//==============================================================================
/** Virtual LCD that shows the active preset name. */
class LcdDisplay : public juce::Component
{
public:
    void setContent (const juce::String& newName, const juce::String& newTag, const juce::String& newMode);
    void paint (juce::Graphics&) override;

private:
    juce::String name, tag, mode;
};

//==============================================================================
class PurityY2KEditor : public juce::AudioProcessorEditor,
                        public juce::FileDragAndDropTarget,
                        private juce::ChangeListener,
                        private juce::Timer
{
public:
    explicit PurityY2KEditor (PurityY2KProcessor&);
    ~PurityY2KEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // drop a .y2k / .xml preset on the window to import it
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    //==========================================================================
    struct Knob
    {
        Knob (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
              const juce::String& paramId, const juce::String& title);

        void setBounds (juce::Rectangle<int> area);

        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Selector
    {
        Selector (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& paramId, const juce::String& title, const juce::StringArray& items);

        void setBounds (juce::Rectangle<int> area);

        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override { refreshFromProcessor(); }
    void timerCallback() override { refreshFromProcessor(); }

    void refreshFromProcessor();
    void stepPreset (int delta);
    void savePresetClicked();
    void importPresetClicked();
    void importFile (const juce::File& file);
    static juce::File getPresetDirectory();

    void drawPanel (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title) const;

    //==========================================================================
    PurityY2KProcessor& processor;
    y2k::Y2KLookAndFeel lookAndFeel;

    // Header
    LcdDisplay lcd;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE PRESET" }, importButton { "IMPORT PRESET" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Oscillators
    Selector osc1Wave, osc2Wave, osc2Oct;
    Knob detune, balance;

    // Voice
    juce::ToggleButton monoButton { "MONO / LEGATO" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAttachment;
    Knob glide, master;

    // Filter
    Knob cutoff, resonance, filterEnv;

    // Amp envelope
    Knob attack, decay, sustain, release;

    // Effects
    Knob chorusMix;
    Knob delayTime, delayFb, delayMix;
    Knob reverbSize, reverbMix;

    // layout rectangles (computed in resized, used by paint)
    juce::Rectangle<int> oscPanel, voicePanel, filterPanel, envPanel, chorusPanel, delayPanel, reverbPanel;

    juce::String cachedName, cachedTag, cachedMode;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PurityY2KEditor)
};

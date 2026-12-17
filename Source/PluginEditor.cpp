#include "PluginEditor.h"

using namespace y2k;

namespace
{
constexpr int kWidth  = 900;
constexpr int kHeight = 520;
}

//==============================================================================
// LCD
//==============================================================================
void LcdDisplay::setContent (const juce::String& n, const juce::String& t, const juce::String& m)
{
    if (n == name && t == tag && m == mode)
        return;
    name = n; tag = t; mode = m;
    repaint();
}

void LcdDisplay::paint (juce::Graphics& g)
{
    using namespace colours;
    auto r = getLocalBounds().toFloat();

    // metal bezel
    g.setGradientFill (juce::ColourGradient::vertical (silverLo.darker (0.3f), r.getY(), silverHi, r.getBottom()));
    g.fillRoundedRectangle (r, 9.0f);
    auto glass = r.reduced (4.0f);
    g.setColour (graphite);
    g.fillRoundedRectangle (glass.expanded (1.5f), 7.0f);

    // screen
    g.setGradientFill (juce::ColourGradient::vertical (lcdDark, glass.getY(), lcdMid, glass.getBottom()));
    g.fillRoundedRectangle (glass, 6.0f);

    // scanlines
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (glass.toNearestInt());
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        for (float y = glass.getY(); y < glass.getBottom(); y += 3.0f)
            g.drawHorizontalLine ((int) y, glass.getX(), glass.getRight());
    }

    const auto monoFont = juce::Font::getDefaultMonospacedFontName();
    auto inner = glass.reduced (12.0f, 6.0f);

    // small status line
    g.setColour (cyber.withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (monoFont, 11.0f, juce::Font::bold)));
    g.drawText (tag,  inner.removeFromTop (14.0f), juce::Justification::centredLeft, false);
    g.drawText (mode, inner.withTop (glass.getBottom() - 20.0f), juce::Justification::centredRight, false);

    // preset name with a soft glow
    auto nameArea = glass.reduced (12.0f, 0.0f).withTrimmedTop (18.0f).withTrimmedBottom (16.0f);
    g.setFont (juce::Font (juce::FontOptions (monoFont, 28.0f, juce::Font::bold)));
    g.setColour (cyber.withAlpha (0.25f));
    g.drawFittedText (name.toUpperCase(), nameArea.translated (0.0f, 1.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
    g.setColour (cyberBright);
    g.drawFittedText (name.toUpperCase(), nameArea.toNearestInt(), juce::Justification::centred, 1, 0.6f);

    // glass reflection
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.10f), glass.getY(),
                                                       juce::Colours::white.withAlpha (0.0f), glass.getCentreY()));
    g.fillRoundedRectangle (glass.withHeight (glass.getHeight() * 0.5f), 6.0f);
}

//==============================================================================
// Knob / Selector helpers
//==============================================================================
PurityY2KEditor::Knob::Knob (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                             const juce::String& paramId, const juce::String& title)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setPopupDisplayEnabled (false, false, nullptr);

    label.setText (title.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);

    parent.addAndMakeVisible (slider);
    parent.addAndMakeVisible (label);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
}

void PurityY2KEditor::Knob::setBounds (juce::Rectangle<int> area)
{
    label.setBounds (area.removeFromTop (16));
    slider.setBounds (area);
}

PurityY2KEditor::Selector::Selector (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                                     const juce::String& paramId, const juce::String& title,
                                     const juce::StringArray& items)
{
    box.addItemList (items, 1);
    label.setText (title.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredLeft);
    label.setInterceptsMouseClicks (false, false);

    parent.addAndMakeVisible (box);
    parent.addAndMakeVisible (label);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, paramId, box);
}

void PurityY2KEditor::Selector::setBounds (juce::Rectangle<int> area)
{
    label.setBounds (area.removeFromTop (15));
    box.setBounds (area.removeFromTop (28));
}

//==============================================================================
// Editor
//==============================================================================
PurityY2KEditor::PurityY2KEditor (PurityY2KProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      osc1Wave (*this, p.apvts, id::osc1Wave, "Osc 1 Wave", waveNames()),
      osc2Wave (*this, p.apvts, id::osc2Wave, "Osc 2 Wave", waveNames()),
      osc2Oct  (*this, p.apvts, id::osc2Oct,  "Osc 2 Octave", octaveNames()),
      detune   (*this, p.apvts, id::osc2Detune, "Detune"),
      balance  (*this, p.apvts, id::oscMix, "Balance"),
      glide    (*this, p.apvts, id::glide, "Glide"),
      master   (*this, p.apvts, id::level, "Master"),
      cutoff   (*this, p.apvts, id::cutoff, "Cutoff"),
      resonance (*this, p.apvts, id::resonance, "Resonance"),
      filterEnv (*this, p.apvts, id::filterEnv, "Env Amount"),
      attack   (*this, p.apvts, id::attack, "Attack"),
      decay    (*this, p.apvts, id::decay, "Decay"),
      sustain  (*this, p.apvts, id::sustain, "Sustain"),
      release  (*this, p.apvts, id::release, "Release"),
      chorusMix (*this, p.apvts, id::chorusMix, "Mix"),
      delayTime (*this, p.apvts, id::delayTime, "Time"),
      delayFb  (*this, p.apvts, id::delayFb, "Feedback"),
      delayMix (*this, p.apvts, id::delayMix, "Mix"),
      reverbSize (*this, p.apvts, id::reverbSize, "Size"),
      reverbMix (*this, p.apvts, id::reverbMix, "Mix")
{
    setLookAndFeel (&lookAndFeel);

    // Header
    addAndMakeVisible (lcd);

    for (int i = 0; i < y2k::kNumFactoryPresets; ++i)
        presetBox.addItem (juce::String (i + 1).paddedLeft ('0', 2) + "  " + y2k::getFactoryPresets()[(size_t) i].name, i + 1);
    presetBox.setTextWhenNothingSelected ("User / Imported preset");
    presetBox.onChange = [this]
    {
        const int sel = presetBox.getSelectedId();
        if (sel > 0)
            processor.loadFactoryPreset (sel - 1);
    };
    addAndMakeVisible (presetBox);

    prevButton.onClick   = [this] { stepPreset (-1); };
    nextButton.onClick   = [this] { stepPreset (+1); };
    saveButton.onClick   = [this] { savePresetClicked(); };
    importButton.onClick = [this] { importPresetClicked(); };
    saveButton.setTooltip ("Export the current sound to a .y2k preset file");
    importButton.setTooltip ("Load a .y2k / .xml preset file (you can also drop it on this window)");
    for (auto* b : { &prevButton, &nextButton, &saveButton, &importButton })
        addAndMakeVisible (b);

    // Voice
    monoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id::mono, monoButton);
    addAndMakeVisible (monoButton);

    setSize (kWidth, kHeight);

    processor.presetBroadcaster.addChangeListener (this);
    refreshFromProcessor();
    startTimerHz (10);
}

PurityY2KEditor::~PurityY2KEditor()
{
    stopTimer();
    processor.presetBroadcaster.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

//==============================================================================
void PurityY2KEditor::refreshFromProcessor()
{
    const int idx = processor.getCurrentFactoryIndex();
    const auto name = processor.getCurrentPresetName();
    const bool mono = processor.apvts.getRawParameterValue (id::mono)->load() > 0.5f;

    const auto tag  = idx >= 0 ? "PRESET " + juce::String (idx + 1).paddedLeft ('0', 2) + "/" + juce::String (y2k::kNumFactoryPresets)
                               : juce::String ("USER PRESET");
    const auto mode = mono ? juce::String ("MONO LEGATO") : "POLY " + juce::String (y2k::kNumVoices);

    lcd.setContent (name, tag, mode);

    // Keep the drop-down in sync without re-triggering onChange (no audio side effects).
    presetBox.setSelectedId (idx >= 0 ? idx + 1 : 0, juce::dontSendNotification);
}

void PurityY2KEditor::stepPreset (int delta)
{
    const int n = y2k::kNumFactoryPresets;
    const int current = processor.getCurrentFactoryIndex();
    const int next = current < 0 ? (delta > 0 ? 0 : n - 1) : (current + delta + n) % n;
    processor.loadFactoryPreset (next);
}

juce::File PurityY2KEditor::getPresetDirectory()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("PurityY2KSynth").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

void PurityY2KEditor::savePresetClicked()
{
    const auto safeName = processor.getCurrentPresetName().replaceCharacters ("\\/:*?\"<>|", "_________");
    const auto initial = getPresetDirectory().getChildFile (safeName.isEmpty() ? "My Preset" : safeName).withFileExtension ("y2k");

    fileChooser = std::make_unique<juce::FileChooser> ("Save Preset", initial, "*.y2k;*.xml");
    const auto chooserFlags = juce::FileBrowserComponent::saveMode
                     | juce::FileBrowserComponent::canSelectFiles
                     | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync (chooserFlags, [safe = juce::Component::SafePointer<PurityY2KEditor> (this)] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (safe == nullptr || file == juce::File())
            return;

        if (! safe->processor.exportPresetToFile (file))
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Save failed",
                                                    "The preset could not be written to:\n" + file.getFullPathName());
    });
}

void PurityY2KEditor::importPresetClicked()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Import Preset", getPresetDirectory(), "*.y2k;*.xml");
    const auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (chooserFlags, [safe = juce::Component::SafePointer<PurityY2KEditor> (this)] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (safe != nullptr && file != juce::File())
            safe->importFile (file);
    });
}

void PurityY2KEditor::importFile (const juce::File& file)
{
    juce::String error;
    if (! processor.importPresetFromFile (file, error))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Import failed", error);
}

bool PurityY2KEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return files.size() == 1 && juce::File (files[0]).hasFileExtension ("y2k;xml");
}

void PurityY2KEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (files.size() == 1)
        importFile (juce::File (files[0]));
}

//==============================================================================
// Painting / layout
//==============================================================================
void PurityY2KEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title) const
{
    using namespace colours;
    auto r = area.toFloat();

    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 8.0f);

    g.setGradientFill (juce::ColourGradient::vertical (silverMid.brighter (0.15f), r.getY(), silverLo.brighter (0.1f), r.getBottom()));
    g.fillRoundedRectangle (r, 8.0f);

    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.drawRoundedRectangle (r.reduced (1.0f), 7.0f, 1.0f);
    g.setColour (graphite.withAlpha (0.85f));
    g.drawRoundedRectangle (r, 8.0f, 1.2f);

    // title strip
    auto strip = r.reduced (8.0f, 0.0f).withTrimmedTop (7.0f).withHeight (17.0f);
    g.setGradientFill (juce::ColourGradient::vertical (graphite.brighter (0.1f), strip.getY(), graphite.darker (0.2f), strip.getBottom()));
    g.fillRoundedRectangle (strip, 4.0f);
    g.setColour (cyberBright);
    g.setFont (uiFont (11.0f));
    g.drawText (title, strip.reduced (8.0f, 0.0f), juce::Justification::centredLeft, false);
    g.setColour (cyber);
    g.fillEllipse (strip.getRight() - 14.0f, strip.getCentreY() - 2.5f, 5.0f, 5.0f);
}

void PurityY2KEditor::paint (juce::Graphics& g)
{
    using namespace colours;
    auto bounds = getLocalBounds().toFloat();

    // brushed-aluminium rack background
    g.setGradientFill (juce::ColourGradient::vertical (silverHi, 0.0f, silverLo.brighter (0.1f), bounds.getBottom()));
    g.fillAll();
    {
        juce::Random rng (42);
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int y = 0; y < getHeight(); y += 2)
            g.drawHorizontalLine (y, 0.0f, (float) getWidth());
        g.setColour (juce::Colours::black.withAlpha (0.025f));
        for (int i = 0; i < 260; ++i)
        {
            const int y = rng.nextInt (getHeight());
            const int x = rng.nextInt (getWidth());
            g.drawHorizontalLine (y, (float) x, (float) (x + 20 + rng.nextInt (120)));
        }
    }

    // header bar
    auto header = bounds.removeFromTop (132.0f);
    g.setGradientFill (juce::ColourGradient::vertical (silverHi.brighter (0.2f), header.getY(), silverMid, header.getBottom()));
    g.fillRect (header);
    g.setColour (graphite);
    g.fillRect (header.getX(), header.getBottom() - 2.0f, header.getWidth(), 2.0f);
    g.setColour (cyber);
    g.fillRect (header.getX(), header.getBottom() - 4.0f, header.getWidth(), 1.5f);

    // logo
    {
        auto logo = juce::Rectangle<float> (26.0f, 14.0f, 280.0f, 60.0f);
        g.setFont (uiFont (50.0f, juce::Font::bold | juce::Font::italic));
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawText ("PURITY", logo.translated (2.0f, 3.0f), juce::Justification::centredLeft, false);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white, logo.getY() + 6.0f, graphite.brighter (0.3f), logo.getBottom() - 6.0f));
        g.drawText ("PURITY", logo, juce::Justification::centredLeft, false);

        g.setFont (uiFont (30.0f, juce::Font::bold | juce::Font::italic));
        g.setColour (cyber.withAlpha (0.3f));
        g.drawText ("Y2K", juce::Rectangle<float> (196.0f, 28.0f, 100.0f, 40.0f), juce::Justification::centredLeft, false);
        g.setColour (cyber);
        g.drawText ("Y2K", juce::Rectangle<float> (195.0f, 27.0f, 100.0f, 40.0f), juce::Justification::centredLeft, false);

        g.setFont (uiFont (11.0f));
        g.setColour (ink);
        g.drawText ("POLYPHONIC ROMPLER SYNTHESIZER", juce::Rectangle<float> (28.0f, 76.0f, 270.0f, 14.0f), juce::Justification::centredLeft, false);
        g.setColour (graphite.withAlpha (0.7f));
        g.drawText ("16 VOICES | DUAL OSC | FX RACK", juce::Rectangle<float> (28.0f, 92.0f, 270.0f, 14.0f), juce::Justification::centredLeft, false);
    }

    // header caption next to the preset buttons
    g.setFont (uiFont (10.0f));
    g.setColour (ink.withAlpha (0.8f));
    g.drawText ("PRESET LIBRARY  (.y2k)", juce::Rectangle<float> (656.0f, 66.0f, 232.0f, 14.0f), juce::Justification::centred, false);

    // panels
    drawPanel (g, oscPanel,    "OSCILLATORS");
    drawPanel (g, voicePanel,  "VOICE");
    drawPanel (g, filterPanel, "FILTER | LOW-PASS");
    drawPanel (g, envPanel,    "AMP ENVELOPE | ADSR");
    drawPanel (g, chorusPanel, "CHORUS");
    drawPanel (g, delayPanel,  "STEREO DELAY");
    drawPanel (g, reverbPanel, "REVERB");

    // rack screws
    for (auto c : { juce::Point<float> (10.0f, 10.0f), { (float) getWidth() - 10.0f, 10.0f },
                    { 10.0f, (float) getHeight() - 10.0f }, { (float) getWidth() - 10.0f, (float) getHeight() - 10.0f } })
        drawScrew (g, c, 4.5f);
}

void PurityY2KEditor::resized()
{
    // Header
    lcd.setBounds (300, 14, 340, 82);
    prevButton.setBounds (300, 100, 30, 24);
    presetBox.setBounds (334, 100, 272, 24);
    nextButton.setBounds (610, 100, 30, 24);
    saveButton.setBounds (656, 20, 108, 36);
    importButton.setBounds (772, 20, 116, 36);

    // Panels
    oscPanel    = { 12, 142, 400, 188 };
    voicePanel  = { 418, 142, 150, 188 };
    filterPanel = { 574, 142, 314, 188 };
    envPanel    = { 12, 338, 340, 170 };
    chorusPanel = { 358, 338, 92, 170 };
    delayPanel  = { 456, 338, 246, 170 };
    reverbPanel = { 708, 338, 180, 170 };

    constexpr int top = 30;   // below the title strip

    // Oscillators: three selectors on the left, two knobs on the right
    {
        auto a = oscPanel.reduced (14, 0).withTrimmedTop (top + 2);
        auto left = a.removeFromLeft (128);
        osc1Wave.setBounds (left.removeFromTop (50));
        osc2Wave.setBounds (left.removeFromTop (50));
        osc2Oct.setBounds  (left.removeFromTop (50));
        a.removeFromLeft (8);
        detune.setBounds  (a.removeFromLeft (a.getWidth() / 2).reduced (2, 6));
        balance.setBounds (a.reduced (2, 6));
    }

    // Voice
    {
        auto a = voicePanel.reduced (12, 0).withTrimmedTop (top + 4);
        monoButton.setBounds (a.removeFromTop (30));
        a.removeFromTop (8);
        glide.setBounds  (a.removeFromLeft (a.getWidth() / 2));
        master.setBounds (a);
    }

    // Filter
    {
        auto a = filterPanel.reduced (8, 0).withTrimmedTop (top + 6);
        const int w = a.getWidth() / 3;
        cutoff.setBounds    (a.removeFromLeft (w));
        resonance.setBounds (a.removeFromLeft (w));
        filterEnv.setBounds (a);
    }

    // Envelope
    {
        auto a = envPanel.reduced (8, 0).withTrimmedTop (top + 2);
        const int w = a.getWidth() / 4;
        attack.setBounds  (a.removeFromLeft (w));
        decay.setBounds   (a.removeFromLeft (w));
        sustain.setBounds (a.removeFromLeft (w));
        release.setBounds (a);
    }

    chorusMix.setBounds (chorusPanel.reduced (4, 0).withTrimmedTop (top + 2));

    {
        auto a = delayPanel.reduced (6, 0).withTrimmedTop (top + 2);
        const int w = a.getWidth() / 3;
        delayTime.setBounds (a.removeFromLeft (w));
        delayFb.setBounds   (a.removeFromLeft (w));
        delayMix.setBounds  (a);
    }

    {
        auto a = reverbPanel.reduced (6, 0).withTrimmedTop (top + 2);
        reverbSize.setBounds (a.removeFromLeft (a.getWidth() / 2));
        reverbMix.setBounds  (a);
    }
}

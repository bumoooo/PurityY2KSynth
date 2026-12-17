#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace y2k;

namespace
{
constexpr const char* kPresetNameAttr = "presetName";
constexpr const char* kFormatAttr     = "formatVersion";
constexpr const char* kSynthAttr      = "synth";
constexpr const char* kSynthId        = "PurityY2KSynth";
}

//==============================================================================
PurityY2KProcessor::PurityY2KProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Y2KSynth", createParameterLayout())
{
    // Start on the first factory preset so the plugin never opens "empty".
    loadFactoryPreset (0);
}

bool PurityY2KProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PurityY2KProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate);
    chorus.prepare (sampleRate);
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate);
    voiceBuffer.setSize (1, juce::jmax (1, samplesPerBlock), false, true, true);
}

//==============================================================================
SynthParams PurityY2KProcessor::readParams() const
{
    auto get = [this] (const char* pid) { return apvts.getRawParameterValue (pid)->load(); };

    SynthParams p;
    p.wave1       = (int) get (id::osc1Wave);
    p.wave2       = (int) get (id::osc2Wave);
    p.oct2        = (int) get (id::osc2Oct) - 2;
    p.detuneCents = get (id::osc2Detune);
    p.mix         = get (id::oscMix);
    p.mono        = get (id::mono) > 0.5f;
    p.glide       = get (id::glide);
    p.attack      = get (id::attack);
    p.decay       = get (id::decay);
    p.sustain     = get (id::sustain);
    p.release     = get (id::release);
    p.cutoff      = get (id::cutoff);
    p.resonance   = get (id::resonance);
    p.filterEnv   = get (id::filterEnv);
    return p;
}

void PurityY2KProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (buffer.getNumChannels() < 2)
        return;

    if (voiceBuffer.getNumSamples() < numSamples)
        voiceBuffer.setSize (1, numSamples, false, false, true);   // only if the host exceeds its announced block size

    const auto params = readParams();
    engine.setMono (params.mono);

    float* mono = voiceBuffer.getWritePointer (0);
    juce::FloatVectorOperations::clear (mono, numSamples);

    // Sample-accurate MIDI: render up to each event, then apply it.
    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (0, numSamples, meta.samplePosition);
        if (evPos > pos)
        {
            engine.render (mono + pos, evPos - pos, params);
            pos = evPos;
        }
        engine.handleMidi (meta.getMessage(), params);
    }
    if (pos < numSamples)
        engine.render (mono + pos, numSamples - pos, params);

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    const float level = apvts.getRawParameterValue (id::level)->load();
    for (int i = 0; i < numSamples; ++i)
        left[i] = right[i] = mono[i] * level;

    // Effects chain: Chorus -> Delay -> Reverb
    chorus.setMix (apvts.getRawParameterValue (id::chorusMix)->load());
    chorus.process (left, right, numSamples);

    delay.setParams (apvts.getRawParameterValue (id::delayTime)->load(),
                     apvts.getRawParameterValue (id::delayFb)->load(),
                     apvts.getRawParameterValue (id::delayMix)->load());
    delay.process (left, right, numSamples);

    reverb.setParams (apvts.getRawParameterValue (id::reverbSize)->load(),
                      apvts.getRawParameterValue (id::reverbMix)->load());
    reverb.process (left, right, numSamples);

    // Gentle safety soft-clip
    for (int i = 0; i < numSamples; ++i)
    {
        left[i]  = std::tanh (left[i]);
        right[i] = std::tanh (right[i]);
    }

    midi.clear();
}

//==============================================================================
// Presets
//==============================================================================
void PurityY2KProcessor::setParameterReal (const char* paramId, float realValue)
{
    if (auto* p = apvts.getParameter (paramId))
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
}

void PurityY2KProcessor::resetAllParametersToDefault()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void PurityY2KProcessor::setCurrentPreset (const juce::String& name, int factoryIndex)
{
    {
        const juce::ScopedLock sl (presetLock);
        presetName = name;
        presetIndex = factoryIndex;
    }
    presetBroadcaster.sendChangeMessage();
}

juce::String PurityY2KProcessor::getCurrentPresetName() const
{
    const juce::ScopedLock sl (presetLock);
    return presetName;
}

int PurityY2KProcessor::getCurrentFactoryIndex() const
{
    const juce::ScopedLock sl (presetLock);
    return presetIndex;
}

void PurityY2KProcessor::loadFactoryPreset (int index)
{
    const auto& all = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) all.size()))
        return;

    const auto& p = all[(size_t) index];

    setParameterReal (id::osc1Wave,   (float) p.wave1);
    setParameterReal (id::osc2Wave,   (float) p.wave2);
    setParameterReal (id::osc2Oct,    (float) (p.oct2 + 2));
    setParameterReal (id::osc2Detune, p.detune);
    setParameterReal (id::oscMix,     p.mix);
    setParameterReal (id::mono,       p.mono ? 1.0f : 0.0f);
    setParameterReal (id::glide,      p.glide);
    setParameterReal (id::attack,     p.attack);
    setParameterReal (id::decay,      p.decay);
    setParameterReal (id::sustain,    p.sustain);
    setParameterReal (id::release,    p.release);
    setParameterReal (id::cutoff,     p.cutoff);
    setParameterReal (id::resonance,  p.resonance);
    setParameterReal (id::filterEnv,  p.filterEnv);
    setParameterReal (id::chorusMix,  p.chorus);
    setParameterReal (id::delayTime,  p.delayMs);
    setParameterReal (id::delayFb,    p.delayFb);
    setParameterReal (id::delayMix,   p.delayMix);
    setParameterReal (id::reverbSize, p.reverbSize);
    setParameterReal (id::reverbMix,  p.reverbMix);
    setParameterReal (id::level,      p.level);

    setCurrentPreset (p.name, index);
}

bool PurityY2KProcessor::exportPresetToFile (const juce::File& fileIn)
{
    auto file = fileIn.hasFileExtension ("y2k;xml") ? fileIn : fileIn.withFileExtension ("y2k");
    const auto name = file.getFileNameWithoutExtension();

    auto state = apvts.copyState();
    state.setProperty (kPresetNameAttr, name, nullptr);
    state.setProperty (kFormatAttr, 1, nullptr);
    state.setProperty (kSynthAttr, kSynthId, nullptr);

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return false;

    if (! file.getParentDirectory().createDirectory().wasOk())
        return false;

    if (! file.replaceWithText (xml->toString()))
        return false;

    setCurrentPreset (name, -1);
    return true;
}

bool PurityY2KProcessor::importPresetFromFile (const juce::File& file, juce::String& errorMessage)
{
    if (! file.existsAsFile())
    {
        errorMessage = "The file does not exist.";
        return false;
    }

    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
    if (xml == nullptr)
    {
        errorMessage = "The file is not a valid preset (XML could not be read).";
        return false;
    }

    if (! xml->hasTagName (apvts.state.getType()))
    {
        errorMessage = "This file is not a PurityY2KSynth preset.";
        return false;
    }

    const auto name = xml->getStringAttribute (kPresetNameAttr, file.getFileNameWithoutExtension());

    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid())
    {
        errorMessage = "The preset data is corrupted.";
        return false;
    }

    resetAllParametersToDefault();   // parameters missing from the file fall back to their defaults
    apvts.replaceState (tree);       // every knob/selector updates instantly via the attachments

    setCurrentPreset (name.isNotEmpty() ? name : file.getFileNameWithoutExtension(), -1);
    return true;
}

//==============================================================================
void PurityY2KProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty (kPresetNameAttr, getCurrentPresetName(), nullptr);
    state.setProperty ("factoryIndex", getCurrentFactoryIndex(), nullptr);

    if (std::unique_ptr<juce::XmlElement> xml { state.createXml() })
        copyXmlToBinary (*xml, destData);
}

void PurityY2KProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    setCurrentPreset (xml->getStringAttribute (kPresetNameAttr, "Init"),
                      xml->getIntAttribute ("factoryIndex", -1));
}

juce::AudioProcessorEditor* PurityY2KProcessor::createEditor()
{
    return new PurityY2KEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PurityY2KProcessor();
}

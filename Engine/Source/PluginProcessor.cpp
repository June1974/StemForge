#include "PluginProcessor.h"
#include "PluginEditor.h"

StemForgeAudioProcessor::StemForgeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, juce::Identifier ("StemForgeParams"), createParameterLayout())
{
    findBundlePath();
    loadResources();
}

StemForgeAudioProcessor::~StemForgeAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout StemForgeAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Master
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 }, "Volume",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.8f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pan", 1 }, "Pan",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));

    // Pitch
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitch_coarse", 1 }, "Pitch Coarse",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 1.0f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitch_fine", 1 }, "Pitch Fine",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f));

    // ADSR
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "attack", 1 }, "Attack",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.001f, 0.3f), 0.01f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "decay", 1 }, "Decay",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.001f, 0.3f), 0.1f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sustain", 1 }, "Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.7f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "release", 1 }, "Release",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.001f, 0.3f), 0.3f));

    // Filter
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filter_type", 1 }, "Filter Type",
        juce::StringArray { "LowPass", "HighPass", "BandPass" }, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filter_cutoff", 1 }, "Filter Cutoff",
        juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.3f), 20000.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filter_resonance", 1 }, "Filter Resonance",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filter_env_amount", 1 }, "Filter Env Amount",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));

    // LFO1
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo1_rate", 1 }, "LFO1 Rate",
        juce::NormalisableRange<float> (0.01f, 50.0f, 0.01f, 0.3f), 1.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfo1_shape", 1 }, "LFO1 Shape",
        juce::StringArray { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo1_depth", 1 }, "LFO1 Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    // LFO2
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo2_rate", 1 }, "LFO2 Rate",
        juce::NormalisableRange<float> (0.01f, 50.0f, 0.01f, 0.3f), 1.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfo2_shape", 1 }, "LFO2 Shape",
        juce::StringArray { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo2_depth", 1 }, "LFO2 Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    // Reverb
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverb_size", 1 }, "Reverb Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverb_damping", 1 }, "Reverb Damping",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverb_mix", 1 }, "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    // Delay
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delay_time", 1 }, "Delay Time",
        juce::NormalisableRange<float> (1.0f, 2000.0f, 1.0f, 0.3f), 300.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delay_feedback", 1 }, "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 0.95f, 0.01f), 0.4f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delay_mix", 1 }, "Delay Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    // Chorus
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorus_rate", 1 }, "Chorus Rate",
        juce::NormalisableRange<float> (0.1f, 10.0f, 0.01f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorus_depth", 1 }, "Chorus Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorus_mix", 1 }, "Chorus Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    // EQ
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eq_low_gain", 1 }, "EQ Low Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eq_mid_gain", 1 }, "EQ Mid Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eq_mid_freq", 1 }, "EQ Mid Freq",
        juce::NormalisableRange<float> (200.0f, 8000.0f, 1.0f, 0.3f), 1000.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eq_high_gain", 1 }, "EQ High Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    // Distortion
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dist_drive", 1 }, "Distortion Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dist_mix", 1 }, "Distortion Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "dist_type", 1 }, "Distortion Type",
        juce::StringArray { "Soft Clip", "Hard Clip", "Tube", "BitCrush" }, 0));

    // Polyphony
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "polyphony", 1 }, "Polyphony", 1, 64, 16));

    // Mod matrix
    ModMatrix tempMatrix;
    tempMatrix.addParameterLayout (layout);

    return layout;
}

void StemForgeAudioProcessor::findBundlePath()
{
    auto pluginFile = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    bundlePath = pluginFile.getParentDirectory();

    // Walk up to find the .vst3 bundle root that contains Resources/
    auto current = bundlePath;
    for (int i = 0; i < 5; ++i)
    {
        auto resDir = current.getChildFile ("Resources");
        if (resDir.isDirectory())
        {
            bundlePath = current;
            resourcesDir = resDir;
            return;
        }
        current = current.getParentDirectory();
    }

    // Fallback: look next to the plugin binary
    resourcesDir = bundlePath.getChildFile ("Resources");
}

void StemForgeAudioProcessor::loadResources()
{
    // Debug log for diagnostics
    auto logFile = resourcesDir.getParentDirectory().getParentDirectory().getChildFile ("StemForgeSampler_debug.log");
    juce::FileLogger debugLog (logFile, "StemForge Sampler Debug Log", 0);

    debugLog.logMessage ("=== Loading Resources ===");
    debugLog.logMessage ("Bundle path: " + bundlePath.getFullPathName());
    debugLog.logMessage ("Resources dir: " + resourcesDir.getFullPathName());
    debugLog.logMessage ("Resources exists: " + juce::String (resourcesDir.isDirectory() ? "YES" : "NO"));

    auto instrumentFile = resourcesDir.getChildFile ("instrument.json");
    debugLog.logMessage ("instrument.json exists: " + juce::String (instrumentFile.existsAsFile() ? "YES" : "NO"));

    bool skinOk = skinLoader.loadFromJson (instrumentFile);
    debugLog.logMessage ("Skin loaded: " + juce::String (skinOk ? "YES" : "NO"));
    debugLog.logMessage ("Instrument name: " + skinLoader.getInstrumentName());
    debugLog.logMessage ("Has background image: " + juce::String (skinLoader.hasBackgroundImage() ? "YES" : "NO"));
    debugLog.logMessage ("Has knob image: " + juce::String (skinLoader.hasKnobImage() ? "YES" : "NO"));

    auto mappingFile = resourcesDir.getChildFile ("mapping.json");
    auto samplesDir = resourcesDir.getChildFile ("samples");
    if (! samplesDir.isDirectory())
        samplesDir = resourcesDir; // samples might be directly in Resources/

    debugLog.logMessage ("mapping.json exists: " + juce::String (mappingFile.existsAsFile() ? "YES" : "NO"));
    debugLog.logMessage ("samples dir: " + samplesDir.getFullPathName());
    debugLog.logMessage ("samples dir exists: " + juce::String (samplesDir.isDirectory() ? "YES" : "NO"));

    bool mappingOk = sampleEngine.loadMapping (mappingFile, samplesDir);
    debugLog.logMessage ("Mapping loaded: " + juce::String (mappingOk ? "YES" : "NO"));
    debugLog.logMessage ("=== Done ===");
}

const juce::String StemForgeAudioProcessor::getName() const
{
    return skinLoader.getInstrumentName();
}

void StemForgeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleEngine.setSampleRate (sampleRate);
    fxChain.prepare (sampleRate, samplesPerBlock);
    lfo1.setSampleRate (sampleRate);
    lfo2.setSampleRate (sampleRate);
}

void StemForgeAudioProcessor::releaseResources() {}

bool StemForgeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void StemForgeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumOutputChannels = getTotalNumOutputChannels();
    for (int i = getTotalNumInputChannels(); i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Update parameters
    updateParametersFromVTS();

    // Clear buffer for additive voice mixing
    buffer.clear();

    // Process MIDI
    for (const auto metadata : midiMessages)
    {
        auto msg = metadata.getMessage();

        if (msg.isNoteOn())
            sampleEngine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            sampleEngine.noteOff (msg.getNoteNumber());
        else if (msg.isPitchWheel())
            sampleEngine.handlePitchWheel (msg.getPitchWheelValue());
        else if (msg.isController())
            sampleEngine.handleController (msg.getControllerNumber(), msg.getControllerValue());
        else if (msg.isAftertouch())
            sampleEngine.handleAftertouch (msg.getNoteNumber(), msg.getAfterTouchValue());
        else if (msg.isChannelPressure())
            sampleEngine.handleChannelPressure (msg.getChannelPressureValue());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            sampleEngine.allNotesOff();
    }

    // Generate LFO values for modulation
    auto numSamples = buffer.getNumSamples();
    for (int i = 0; i < numSamples; ++i)
    {
        lfo1.getNextSample();
        lfo2.getNextSample();
    }

    // Update mod matrix
    ModMatrix::SourceValues srcVals;
    srcVals.lfo1       = lfo1.getCurrentValue() * parameters.getRawParameterValue ("lfo1_depth")->load();
    srcVals.lfo2       = lfo2.getCurrentValue() * parameters.getRawParameterValue ("lfo2_depth")->load();
    srcVals.velocity   = 0.5f; // average, per-voice modulation handled in voice
    srcVals.modWheel   = sampleEngine.getModWheelValue();
    srcVals.pitchBend  = sampleEngine.getPitchBendValue();
    srcVals.aftertouch = sampleEngine.getAftertouchValue();
    srcVals.keyTrack   = 0.0f;
    srcVals.filterEnv  = 0.0f;
    srcVals.pitchEnv   = 0.0f;

    modMatrix.updateFromValueTree (parameters);
    modMatrix.process (srcVals);

    // Apply mod matrix to engine (global-level modulation)
    auto& destVals = modMatrix.getDestinationValues();

    // Process voices
    sampleEngine.processBlock (buffer);

    // Apply FX chain
    fxChain.updateFromValueTree (parameters);

    // Apply mod matrix to FX
    fxChain.getReverb().setMix (
        juce::jlimit (0.0f, 1.0f, parameters.getRawParameterValue ("reverb_mix")->load() + destVals.reverbMix));
    fxChain.getDelay().setDelayTime (
        juce::jlimit (1.0f, 2000.0f, parameters.getRawParameterValue ("delay_time")->load() + destVals.delayTime * 500.0f));

    fxChain.processBlock (buffer);

    // Apply master volume and pan
    float volume = parameters.getRawParameterValue ("volume")->load() + destVals.volume;
    volume = juce::jlimit (0.0f, 1.0f, volume);

    float pan = parameters.getRawParameterValue ("pan")->load() + destVals.pan;
    pan = juce::jlimit (-1.0f, 1.0f, pan);

    float panL = std::cos ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
    float panR = std::sin ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);

    if (buffer.getNumChannels() >= 1)
        buffer.applyGain (0, 0, numSamples, volume * panL);
    if (buffer.getNumChannels() >= 2)
        buffer.applyGain (1, 0, numSamples, volume * panR);
}

void StemForgeAudioProcessor::updateParametersFromVTS()
{
    // ADSR
    sampleEngine.setADSR (
        parameters.getRawParameterValue ("attack")->load(),
        parameters.getRawParameterValue ("decay")->load(),
        parameters.getRawParameterValue ("sustain")->load(),
        parameters.getRawParameterValue ("release")->load());

    // Filter
    auto* filterTypeParam = dynamic_cast<juce::AudioParameterChoice*> (parameters.getParameter ("filter_type"));
    FilterEngine::Type filterType = FilterEngine::Type::LowPass;
    if (filterTypeParam != nullptr)
        filterType = static_cast<FilterEngine::Type> (filterTypeParam->getIndex());

    sampleEngine.setFilter (
        filterType,
        parameters.getRawParameterValue ("filter_cutoff")->load(),
        parameters.getRawParameterValue ("filter_resonance")->load());

    sampleEngine.setFilterEnvelope (
        parameters.getRawParameterValue ("attack")->load(),
        parameters.getRawParameterValue ("decay")->load(),
        parameters.getRawParameterValue ("sustain")->load(),
        parameters.getRawParameterValue ("release")->load(),
        parameters.getRawParameterValue ("filter_env_amount")->load());

    // Pitch
    sampleEngine.setPitch (
        parameters.getRawParameterValue ("pitch_coarse")->load(),
        parameters.getRawParameterValue ("pitch_fine")->load());

    // LFOs
    lfo1.setRate (parameters.getRawParameterValue ("lfo1_rate")->load());
    lfo2.setRate (parameters.getRawParameterValue ("lfo2_rate")->load());

    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (parameters.getParameter ("lfo1_shape")))
        lfo1.setShape (p->getIndex());
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (parameters.getParameter ("lfo2_shape")))
        lfo2.setShape (p->getIndex());

    // Polyphony
    auto polyVal = static_cast<int> (parameters.getRawParameterValue ("polyphony")->load());
    sampleEngine.setPolyphony (polyVal);
}

void StemForgeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void StemForgeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* StemForgeAudioProcessor::createEditor()
{
    return new StemForgeAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StemForgeAudioProcessor();
}

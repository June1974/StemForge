#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "SampleEngine.h"
#include "FXChain.h"
#include "ModMatrix.h"
#include "LFO.h"
#include "SkinLoader.h"

class StemForgeAudioProcessor : public juce::AudioProcessor
{
public:
    StemForgeAudioProcessor();
    ~StemForgeAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override;

    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override    { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() { return parameters; }
    SkinLoader& getSkinLoader() { return skinLoader; }
    SampleEngine& getSampleEngine() { return sampleEngine; }
    ModMatrix& getModMatrix() { return modMatrix; }

private:
    juce::AudioProcessorValueTreeState parameters;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    SkinLoader skinLoader;
    SampleEngine sampleEngine;
    FXChain fxChain;
    ModMatrix modMatrix;
    LFO lfo1, lfo2;

    juce::File bundlePath;
    juce::File resourcesDir;

    void findBundlePath();
    void loadResources();
    void updateParametersFromVTS();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StemForgeAudioProcessor)
};

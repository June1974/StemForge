#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>

class EQEffect
{
public:
    EQEffect();

    void prepare (double sampleRate, int blockSize);
    void processBlock (juce::AudioBuffer<float>& buffer);
    void reset();

    void setLowGain (float dB);
    void setMidGain (float dB);
    void setMidFreq (float hz);
    void setHighGain (float dB);
    void setBypassed (bool shouldBypass);
    bool isBypassed() const { return bypassed; }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    juce::dsp::ProcessorDuplicator<Filter, Coeffs> lowShelf;
    juce::dsp::ProcessorDuplicator<Filter, Coeffs> midPeak;
    juce::dsp::ProcessorDuplicator<Filter, Coeffs> highShelf;

    double currentSampleRate = 44100.0;
    float lowGainDb   = 0.0f;
    float midGainDb   = 0.0f;
    float midFreqHz   = 1000.0f;
    float highGainDb  = 0.0f;
    bool bypassed     = false;
    bool prepared     = false;

    void updateFilters();
};

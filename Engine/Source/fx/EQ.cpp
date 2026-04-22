#include "EQ.h"

EQEffect::EQEffect() {}

void EQEffect::prepare (double sampleRate, int blockSize)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (blockSize);
    spec.numChannels      = 2;

    lowShelf.prepare (spec);
    midPeak.prepare (spec);
    highShelf.prepare (spec);

    prepared = true;
    updateFilters();
}

void EQEffect::processBlock (juce::AudioBuffer<float>& buffer)
{
    if (bypassed || ! prepared)
        return;

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    lowShelf.process (context);
    midPeak.process (context);
    highShelf.process (context);
}

void EQEffect::reset()
{
    if (prepared)
    {
        lowShelf.reset();
        midPeak.reset();
        highShelf.reset();
    }
}

void EQEffect::setLowGain (float dB)
{
    lowGainDb = juce::jlimit (-12.0f, 12.0f, dB);
    if (prepared) updateFilters();
}

void EQEffect::setMidGain (float dB)
{
    midGainDb = juce::jlimit (-12.0f, 12.0f, dB);
    if (prepared) updateFilters();
}

void EQEffect::setMidFreq (float hz)
{
    midFreqHz = juce::jlimit (200.0f, 8000.0f, hz);
    if (prepared) updateFilters();
}

void EQEffect::setHighGain (float dB)
{
    highGainDb = juce::jlimit (-12.0f, 12.0f, dB);
    if (prepared) updateFilters();
}

void EQEffect::setBypassed (bool shouldBypass)
{
    bypassed = shouldBypass;
}

void EQEffect::updateFilters()
{
    float lowGainLin  = juce::Decibels::decibelsToGain (lowGainDb);
    float midGainLin  = juce::Decibels::decibelsToGain (midGainDb);
    float highGainLin = juce::Decibels::decibelsToGain (highGainDb);

    *lowShelf.state  = *Coeffs::makeLowShelf (currentSampleRate, 200.0, 0.707, lowGainLin);
    *midPeak.state   = *Coeffs::makePeakFilter (currentSampleRate, static_cast<double> (midFreqHz), 1.0, midGainLin);
    *highShelf.state = *Coeffs::makeHighShelf (currentSampleRate, 4000.0, 0.707, highGainLin);
}

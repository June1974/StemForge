#include "Reverb.h"

ReverbEffect::ReverbEffect()
{
    params.roomSize   = 0.5f;
    params.damping    = 0.5f;
    params.width      = 1.0f;
    params.wetLevel   = 0.33f;
    params.dryLevel   = 0.67f;
    params.freezeMode = 0.0f;
}

void ReverbEffect::prepare (double sampleRate, int blockSize)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (blockSize);
    spec.numChannels      = 2;

    reverb.prepare (spec);
    reverb.setParameters (params);
    prepared = true;
}

void ReverbEffect::processBlock (juce::AudioBuffer<float>& buffer)
{
    if (bypassed || ! prepared)
        return;

    auto numSamples  = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    // Store dry signal
    juce::AudioBuffer<float> dry (numChannels, numSamples);
    for (int ch = 0; ch < numChannels; ++ch)
        dry.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    // Process reverb (wet)
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    reverb.process (context);

    // Mix dry/wet
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* wetData = buffer.getWritePointer (ch);
        auto* dryData = dry.getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
            wetData[i] = dryData[i] * (1.0f - mix) + wetData[i] * mix;
    }
}

void ReverbEffect::reset()
{
    if (prepared)
        reverb.reset();
}

void ReverbEffect::setRoomSize (float size)
{
    params.roomSize = juce::jlimit (0.0f, 1.0f, size);
    reverb.setParameters (params);
}

void ReverbEffect::setDamping (float damping)
{
    params.damping = juce::jlimit (0.0f, 1.0f, damping);
    reverb.setParameters (params);
}

void ReverbEffect::setWidth (float width)
{
    params.width = juce::jlimit (0.0f, 1.0f, width);
    reverb.setParameters (params);
}

void ReverbEffect::setMix (float wetDryMix)
{
    mix = juce::jlimit (0.0f, 1.0f, wetDryMix);
}

void ReverbEffect::setBypassed (bool shouldBypass)
{
    bypassed = shouldBypass;
}

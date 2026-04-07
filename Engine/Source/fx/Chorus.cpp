#include "Chorus.h"

ChorusEffect::ChorusEffect() {}

void ChorusEffect::prepare (double newSampleRate, int /*blockSize*/)
{
    sampleRate = newSampleRate;
    maxDelaySamples = static_cast<int> (sampleRate * 0.05) + 1; // 50ms max modulated delay

    delayLineL.assign (static_cast<size_t> (maxDelaySamples), 0.0f);
    delayLineR.assign (static_cast<size_t> (maxDelaySamples), 0.0f);
    writePos = 0;
    lfoPhaseL = 0.0;
    lfoPhaseR = 0.25; // offset for stereo widening
    prepared = true;
}

void ChorusEffect::processBlock (juce::AudioBuffer<float>& buffer)
{
    if (bypassed || ! prepared)
        return;

    auto numSamples  = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    auto* leftData  = buffer.getWritePointer (0);
    auto* rightData = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    double phaseInc = static_cast<double> (rate) / sampleRate;

    // Base delay ~7ms, modulated by depth up to ~15ms
    float baseDelaySamples = static_cast<float> (sampleRate * 0.007);
    float modRange         = static_cast<float> (sampleRate * 0.015) * depth;

    for (int i = 0; i < numSamples; ++i)
    {
        float inputL = leftData[i];
        float inputR = (rightData != nullptr) ? rightData[i] : inputL;

        delayLineL[static_cast<size_t> (writePos)] = inputL;
        delayLineR[static_cast<size_t> (writePos)] = inputR;

        float lfoL = std::sin (static_cast<float> (lfoPhaseL) * juce::MathConstants<float>::twoPi);
        float lfoR = std::sin (static_cast<float> (lfoPhaseR) * juce::MathConstants<float>::twoPi);

        float delayL = baseDelaySamples + lfoL * modRange;
        float delayR = baseDelaySamples + lfoR * modRange;

        delayL = juce::jlimit (1.0f, static_cast<float> (maxDelaySamples - 1), delayL);
        delayR = juce::jlimit (1.0f, static_cast<float> (maxDelaySamples - 1), delayR);

        float readL = static_cast<float> (writePos) - delayL;
        float readR = static_cast<float> (writePos) - delayR;

        if (readL < 0.0f) readL += static_cast<float> (maxDelaySamples);
        if (readR < 0.0f) readR += static_cast<float> (maxDelaySamples);

        float wetL = readInterpolated (delayLineL, readL);
        float wetR = readInterpolated (delayLineR, readR);

        leftData[i] = inputL * (1.0f - mix) + wetL * mix;
        if (rightData != nullptr)
            rightData[i] = inputR * (1.0f - mix) + wetR * mix;

        lfoPhaseL += phaseInc;
        lfoPhaseR += phaseInc;
        if (lfoPhaseL >= 1.0) lfoPhaseL -= 1.0;
        if (lfoPhaseR >= 1.0) lfoPhaseR -= 1.0;

        writePos = (writePos + 1) % maxDelaySamples;
    }
}

void ChorusEffect::reset()
{
    std::fill (delayLineL.begin(), delayLineL.end(), 0.0f);
    std::fill (delayLineR.begin(), delayLineR.end(), 0.0f);
    writePos = 0;
    lfoPhaseL = 0.0;
    lfoPhaseR = 0.25;
}

void ChorusEffect::setRate (float hz)
{
    rate = juce::jlimit (0.1f, 10.0f, hz);
}

void ChorusEffect::setDepth (float newDepth)
{
    depth = juce::jlimit (0.0f, 1.0f, newDepth);
}

void ChorusEffect::setMix (float wetDryMix)
{
    mix = juce::jlimit (0.0f, 1.0f, wetDryMix);
}

void ChorusEffect::setBypassed (bool shouldBypass)
{
    bypassed = shouldBypass;
}

float ChorusEffect::readInterpolated (const std::vector<float>& buf, float position) const
{
    int pos0 = static_cast<int> (position);
    int pos1 = (pos0 + 1) % maxDelaySamples;
    float frac = position - static_cast<float> (pos0);

    return buf[static_cast<size_t> (pos0)] * (1.0f - frac)
         + buf[static_cast<size_t> (pos1)] * frac;
}

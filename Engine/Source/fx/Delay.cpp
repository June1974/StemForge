#include "Delay.h"
#include <cmath>

DelayEffect::DelayEffect() {}

void DelayEffect::prepare (double newSampleRate, int /*blockSize*/)
{
    sampleRate = newSampleRate;
    maxDelaySamples = static_cast<int> (sampleRate * 2.0) + 1; // 2 seconds max

    bufferL.assign (static_cast<size_t> (maxDelaySamples), 0.0f);
    bufferR.assign (static_cast<size_t> (maxDelaySamples), 0.0f);
    writePos = 0;
    prepared = true;
}

void DelayEffect::processBlock (juce::AudioBuffer<float>& buffer)
{
    if (bypassed || ! prepared)
        return;

    auto numSamples  = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    auto* leftIn  = buffer.getWritePointer (0);
    auto* rightIn = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    float delaySamples = static_cast<float> (delayTimeMs * 0.001 * sampleRate);
    delaySamples = juce::jlimit (1.0f, static_cast<float> (maxDelaySamples - 1), delaySamples);

    float feedbackClamped = juce::jlimit (0.0f, 0.95f, feedback);

    for (int i = 0; i < numSamples; ++i)
    {
        float dryL = leftIn[i];
        float dryR = (rightIn != nullptr) ? rightIn[i] : dryL;

        float delayedL = readSample (bufferL, delaySamples);
        float delayedR = readSample (bufferR, delaySamples);

        float wetL, wetR;

        if (pingPong)
        {
            wetL = delayedR;
            wetR = delayedL;
            bufferL[static_cast<size_t> (writePos)] = dryL + delayedR * feedbackClamped;
            bufferR[static_cast<size_t> (writePos)] = dryR + delayedL * feedbackClamped;
        }
        else
        {
            wetL = delayedL;
            wetR = delayedR;
            bufferL[static_cast<size_t> (writePos)] = dryL + delayedL * feedbackClamped;
            bufferR[static_cast<size_t> (writePos)] = dryR + delayedR * feedbackClamped;
        }

        leftIn[i] = dryL * (1.0f - mix) + wetL * mix;
        if (rightIn != nullptr)
            rightIn[i] = dryR * (1.0f - mix) + wetR * mix;

        writePos = (writePos + 1) % maxDelaySamples;
    }
}

void DelayEffect::reset()
{
    std::fill (bufferL.begin(), bufferL.end(), 0.0f);
    std::fill (bufferR.begin(), bufferR.end(), 0.0f);
    writePos = 0;
}

void DelayEffect::setDelayTime (float milliseconds)
{
    delayTimeMs = juce::jlimit (1.0f, 2000.0f, milliseconds);
}

void DelayEffect::setFeedback (float amount)
{
    feedback = juce::jlimit (0.0f, 0.95f, amount);
}

void DelayEffect::setMix (float wetDryMix)
{
    mix = juce::jlimit (0.0f, 1.0f, wetDryMix);
}

void DelayEffect::setPingPong (bool enabled)
{
    pingPong = enabled;
}

void DelayEffect::setBypassed (bool shouldBypass)
{
    bypassed = shouldBypass;
}

float DelayEffect::readSample (const std::vector<float>& delayBuffer, float delaySamples) const
{
    float readPosF = static_cast<float> (writePos) - delaySamples;
    if (readPosF < 0.0f)
        readPosF += static_cast<float> (maxDelaySamples);

    int readPos0 = static_cast<int> (readPosF);
    int readPos1 = (readPos0 + 1) % maxDelaySamples;
    float frac   = readPosF - static_cast<float> (readPos0);

    return delayBuffer[static_cast<size_t> (readPos0)] * (1.0f - frac)
         + delayBuffer[static_cast<size_t> (readPos1)] * frac;
}

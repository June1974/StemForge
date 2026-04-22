#include "MultiEnvelope.h"
#include <cmath>

MultiEnvelope::MultiEnvelope()
{
    recalculateRates();
}

void MultiEnvelope::setSampleRate (double newSampleRate)
{
    sampleRate = newSampleRate;
    recalculateRates();
}

void MultiEnvelope::setParameters (float attackSeconds, float decaySeconds, float sustainLevel, float releaseSeconds)
{
    attack  = juce::jmax (0.001f, attackSeconds);
    decay   = juce::jmax (0.001f, decaySeconds);
    sustain = juce::jlimit (0.0f, 1.0f, sustainLevel);
    release = juce::jmax (0.001f, releaseSeconds);
    recalculateRates();
}

void MultiEnvelope::setAmount (float newAmount)
{
    amount = juce::jlimit (-1.0f, 1.0f, newAmount);
}

void MultiEnvelope::noteOn()
{
    state = State::Attack;
}

void MultiEnvelope::noteOff()
{
    if (state != State::Idle)
        state = State::Release;
}

void MultiEnvelope::reset()
{
    state = State::Idle;
    envelopeValue = 0.0f;
}

float MultiEnvelope::getNextSample()
{
    switch (state)
    {
        case State::Idle:
            return 0.0f;

        case State::Attack:
            envelopeValue += attackRate;
            if (envelopeValue >= 1.0f)
            {
                envelopeValue = 1.0f;
                state = State::Decay;
            }
            break;

        case State::Decay:
            envelopeValue -= decayRate;
            if (envelopeValue <= sustain)
            {
                envelopeValue = sustain;
                state = State::Sustain;
            }
            break;

        case State::Sustain:
            envelopeValue = sustain;
            break;

        case State::Release:
            envelopeValue -= releaseRate;
            if (envelopeValue <= 0.0f)
            {
                envelopeValue = 0.0f;
                state = State::Idle;
            }
            break;
    }

    return envelopeValue * amount;
}

bool MultiEnvelope::isActive() const
{
    return state != State::Idle;
}

void MultiEnvelope::recalculateRates()
{
    float samplesPerMs = static_cast<float> (sampleRate) / 1000.0f;

    float attackSamples  = attack * 1000.0f * samplesPerMs;
    float decaySamples   = decay * 1000.0f * samplesPerMs;
    float releaseSamples = release * 1000.0f * samplesPerMs;

    attackRate  = (attackSamples  > 0.0f) ? (1.0f / attackSamples) : 1.0f;
    decayRate   = (decaySamples   > 0.0f) ? ((1.0f - sustain) / decaySamples) : 1.0f;
    releaseRate = (releaseSamples > 0.0f) ? (sustain / releaseSamples) : 1.0f;
}

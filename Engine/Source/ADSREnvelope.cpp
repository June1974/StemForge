#include "ADSREnvelope.h"
#include <algorithm>
#include <cmath>

ADSREnvelope::ADSREnvelope()
{
    recalculateRates();
}

void ADSREnvelope::setSampleRate (double newSampleRate)
{
    sampleRate = newSampleRate;
    recalculateRates();
}

void ADSREnvelope::setParameters (float attackSeconds, float decaySeconds, float sustainLevel, float releaseSeconds)
{
    attack  = juce::jmax (0.001f, attackSeconds);
    decay   = juce::jmax (0.001f, decaySeconds);
    sustain = juce::jlimit (0.0f, 1.0f, sustainLevel);
    release = juce::jmax (0.001f, releaseSeconds);
    recalculateRates();
}

void ADSREnvelope::noteOn()
{
    state = State::Attack;
}

void ADSREnvelope::noteOff()
{
    if (state != State::Idle)
        state = State::Release;
}

void ADSREnvelope::reset()
{
    state = State::Idle;
    envelopeValue = 0.0f;
}

float ADSREnvelope::getNextSample()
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

    return envelopeValue;
}

bool ADSREnvelope::isActive() const
{
    return state != State::Idle;
}

void ADSREnvelope::recalculateRates()
{
    float samplesPerMs = static_cast<float> (sampleRate) / 1000.0f;

    float attackSamples  = attack * 1000.0f * samplesPerMs;
    float decaySamples   = decay * 1000.0f * samplesPerMs;
    float releaseSamples = release * 1000.0f * samplesPerMs;

    attackRate  = (attackSamples  > 0.0f) ? (1.0f / attackSamples) : 1.0f;
    decayRate   = (decaySamples   > 0.0f) ? ((1.0f - sustain) / decaySamples) : 1.0f;
    releaseRate = (releaseSamples > 0.0f) ? (sustain / releaseSamples) : 1.0f;
}

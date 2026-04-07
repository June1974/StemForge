#pragma once

#include <juce_core/juce_core.h>

class MultiEnvelope
{
public:
    enum class State { Idle, Attack, Decay, Sustain, Release };

    MultiEnvelope();

    void setSampleRate (double newSampleRate);
    void setParameters (float attackSeconds, float decaySeconds, float sustainLevel, float releaseSeconds);
    void setAmount (float newAmount);

    void noteOn();
    void noteOff();
    void reset();

    float getNextSample();
    float getRawValue() const { return envelopeValue; }
    bool isActive() const;
    State getState() const { return state; }

private:
    State state = State::Idle;
    double sampleRate = 44100.0;

    float attack  = 0.01f;
    float decay   = 0.1f;
    float sustain  = 0.5f;
    float release  = 0.3f;
    float amount   = 1.0f;

    float envelopeValue = 0.0f;

    float attackRate  = 0.0f;
    float decayRate   = 0.0f;
    float releaseRate = 0.0f;

    void recalculateRates();
};

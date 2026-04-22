#pragma once

#include <juce_core/juce_core.h>

class ADSREnvelope
{
public:
    enum class State { Idle, Attack, Decay, Sustain, Release };

    ADSREnvelope();

    void setSampleRate (double newSampleRate);
    void setParameters (float attackSeconds, float decaySeconds, float sustainLevel, float releaseSeconds);

    void noteOn();
    void noteOff();
    void reset();

    float getNextSample();
    bool isActive() const;
    State getState() const { return state; }

private:
    State state = State::Idle;
    double sampleRate = 44100.0;

    float attack  = 0.01f;
    float decay   = 0.1f;
    float sustain  = 0.7f;
    float release  = 0.3f;

    float envelopeValue = 0.0f;

    float attackRate  = 0.0f;
    float decayRate   = 0.0f;
    float releaseRate = 0.0f;

    void recalculateRates();
};

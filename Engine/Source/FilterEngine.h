#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

class FilterEngine
{
public:
    enum class Type { LowPass, HighPass, BandPass };

    FilterEngine();

    void setSampleRate (double newSampleRate);
    void setType (Type newType);
    void setCutoff (float frequencyHz);
    void setResonance (float newResonance);

    void reset();
    float processSample (float input);

    void setModulatedCutoff (float frequencyHz);

private:
    Type filterType = Type::LowPass;
    double sampleRate = 44100.0;

    float cutoff    = 1000.0f;
    float resonance = 0.0f;
    float modCutoff = 1000.0f;

    // SVF state
    float ic1eq = 0.0f;
    float ic2eq = 0.0f;

    float g  = 0.0f;
    float k  = 0.0f;
    float a1 = 0.0f;
    float a2 = 0.0f;
    float a3 = 0.0f;

    void updateCoefficients();
};

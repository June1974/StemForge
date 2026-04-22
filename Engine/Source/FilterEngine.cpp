#include "FilterEngine.h"

FilterEngine::FilterEngine()
{
    updateCoefficients();
}

void FilterEngine::setSampleRate (double newSampleRate)
{
    sampleRate = newSampleRate;
    updateCoefficients();
}

void FilterEngine::setType (Type newType)
{
    filterType = newType;
}

void FilterEngine::setCutoff (float frequencyHz)
{
    cutoff = juce::jlimit (20.0f, 20000.0f, frequencyHz);
    modCutoff = cutoff;
    updateCoefficients();
}

void FilterEngine::setResonance (float newResonance)
{
    resonance = juce::jlimit (0.0f, 1.0f, newResonance);
    updateCoefficients();
}

void FilterEngine::reset()
{
    ic1eq = 0.0f;
    ic2eq = 0.0f;
}

void FilterEngine::setModulatedCutoff (float frequencyHz)
{
    modCutoff = juce::jlimit (20.0f, 20000.0f, frequencyHz);
    updateCoefficients();
}

float FilterEngine::processSample (float input)
{
    float v3 = input - ic2eq;
    float v1 = a1 * ic1eq + a2 * v3;
    float v2 = ic2eq + a2 * ic1eq + a3 * v3;

    ic1eq = 2.0f * v1 - ic1eq;
    ic2eq = 2.0f * v2 - ic2eq;

    switch (filterType)
    {
        case Type::LowPass:  return v2;
        case Type::HighPass: return input - k * v1 - v2;
        case Type::BandPass: return v1;
        default:             return v2;
    }
}

void FilterEngine::updateCoefficients()
{
    float freq = modCutoff;
    float nyquist = static_cast<float> (sampleRate) * 0.5f;
    freq = juce::jlimit (20.0f, nyquist - 1.0f, freq);

    g  = std::tan (juce::MathConstants<float>::pi * freq / static_cast<float> (sampleRate));
    k  = 2.0f - 2.0f * resonance;
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}

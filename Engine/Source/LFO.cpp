#include "LFO.h"

LFO::LFO()
{
    recalculatePhaseIncrement();
}

void LFO::setSampleRate (double newSampleRate)
{
    sampleRate = newSampleRate;
    recalculatePhaseIncrement();
}

void LFO::setRate (float hz)
{
    rate = juce::jlimit (0.01f, 50.0f, hz);
    recalculatePhaseIncrement();
}

void LFO::setShape (Shape newShape)
{
    shape = newShape;
}

void LFO::setShape (int shapeIndex)
{
    shape = static_cast<Shape> (juce::jlimit (0, 4, shapeIndex));
}

void LFO::setResetOnNoteOn (bool shouldReset)
{
    resetOnNote = shouldReset;
}

void LFO::reset()
{
    phase = 0.0;
    currentValue = 0.0f;
    sAndHNeedsUpdate = true;
}

void LFO::noteOn()
{
    if (resetOnNote)
        reset();
}

float LFO::getNextSample()
{
    float output = 0.0f;

    switch (shape)
    {
        case Shape::Sine:
            output = std::sin (static_cast<float> (phase) * juce::MathConstants<float>::twoPi);
            break;

        case Shape::Triangle:
        {
            float p = static_cast<float> (phase);
            if (p < 0.25f)
                output = p * 4.0f;
            else if (p < 0.75f)
                output = 1.0f - (p - 0.25f) * 4.0f;
            else
                output = -1.0f + (p - 0.75f) * 4.0f;
            break;
        }

        case Shape::Saw:
            output = 2.0f * static_cast<float> (phase) - 1.0f;
            break;

        case Shape::Square:
            output = (phase < 0.5) ? 1.0f : -1.0f;
            break;

        case Shape::SampleAndHold:
            if (sAndHNeedsUpdate)
            {
                sAndHValue = dist (rng);
                sAndHNeedsUpdate = false;
            }
            output = sAndHValue;
            break;
    }

    phase += phaseInc;
    if (phase >= 1.0)
    {
        phase -= 1.0;
        if (shape == Shape::SampleAndHold)
            sAndHNeedsUpdate = true;
    }

    currentValue = output;
    return output;
}

void LFO::recalculatePhaseIncrement()
{
    phaseInc = static_cast<double> (rate) / sampleRate;
}

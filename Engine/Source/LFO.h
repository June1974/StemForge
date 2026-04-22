#pragma once

#include <juce_core/juce_core.h>
#include <cmath>
#include <random>

class LFO
{
public:
    enum class Shape { Sine, Triangle, Saw, Square, SampleAndHold };

    LFO();

    void setSampleRate (double newSampleRate);
    void setRate (float hz);
    void setShape (Shape newShape);
    void setShape (int shapeIndex);
    void setResetOnNoteOn (bool shouldReset);

    void reset();
    void noteOn();
    float getNextSample();
    float getCurrentValue() const { return currentValue; }

private:
    double sampleRate = 44100.0;
    float rate        = 1.0f;
    Shape shape       = Shape::Sine;
    bool resetOnNote  = true;

    double phase       = 0.0;
    double phaseInc    = 0.0;
    float currentValue = 0.0f;
    float sAndHValue   = 0.0f;
    bool sAndHNeedsUpdate = true;

    std::mt19937 rng { std::random_device{}() };
    std::uniform_real_distribution<float> dist { -1.0f, 1.0f };

    void recalculatePhaseIncrement();
};

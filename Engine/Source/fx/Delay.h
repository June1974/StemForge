#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <vector>

class DelayEffect
{
public:
    DelayEffect();

    void prepare (double sampleRate, int blockSize);
    void processBlock (juce::AudioBuffer<float>& buffer);
    void reset();

    void setDelayTime (float milliseconds);
    void setFeedback (float amount);
    void setMix (float wetDryMix);
    void setPingPong (bool enabled);
    void setBypassed (bool shouldBypass);
    bool isBypassed() const { return bypassed; }

private:
    double sampleRate = 44100.0;
    int maxDelaySamples = 0;

    float delayTimeMs  = 300.0f;
    float feedback     = 0.4f;
    float mix          = 0.3f;
    bool pingPong      = false;
    bool bypassed      = false;
    bool prepared      = false;

    std::vector<float> bufferL;
    std::vector<float> bufferR;
    int writePos = 0;

    float readSample (const std::vector<float>& delayBuffer, float delaySamples) const;
};

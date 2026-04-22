#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <vector>
#include <cmath>

class ChorusEffect
{
public:
    ChorusEffect();

    void prepare (double sampleRate, int blockSize);
    void processBlock (juce::AudioBuffer<float>& buffer);
    void reset();

    void setRate (float hz);
    void setDepth (float newDepth);
    void setMix (float wetDryMix);
    void setBypassed (bool shouldBypass);
    bool isBypassed() const { return bypassed; }

private:
    double sampleRate  = 44100.0;
    int maxDelaySamples = 0;

    float rate   = 0.5f;
    float depth  = 0.5f;
    float mix    = 0.5f;
    bool bypassed = false;
    bool prepared = false;

    std::vector<float> delayLineL;
    std::vector<float> delayLineR;
    int writePos = 0;

    double lfoPhaseL = 0.0;
    double lfoPhaseR = 0.0;

    float readInterpolated (const std::vector<float>& buffer, float position) const;
};

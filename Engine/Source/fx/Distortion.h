#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <cmath>

class DistortionEffect
{
public:
    enum class Type { SoftClip, HardClip, Tube, BitCrush };

    DistortionEffect();

    void prepare (double sampleRate, int blockSize);
    void processBlock (juce::AudioBuffer<float>& buffer);
    void reset();

    void setDrive (float amount);
    void setMix (float wetDryMix);
    void setType (Type newType);
    void setType (int typeIndex);
    void setBypassed (bool shouldBypass);
    bool isBypassed() const { return bypassed; }

private:
    Type distType  = Type::SoftClip;
    float drive    = 1.0f;
    float mix      = 0.5f;
    bool bypassed  = false;
    bool prepared  = false;

    float processSample (float input) const;
};

#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>

class ReverbEffect
{
public:
    ReverbEffect();

    void prepare (double sampleRate, int blockSize);
    void processBlock (juce::AudioBuffer<float>& buffer);
    void reset();

    void setRoomSize (float size);
    void setDamping (float damping);
    void setWidth (float width);
    void setMix (float wetDryMix);
    void setBypassed (bool shouldBypass);
    bool isBypassed() const { return bypassed; }

private:
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters params;

    float mix      = 0.3f;
    bool bypassed  = false;
    bool prepared  = false;
};

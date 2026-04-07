#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "fx/Reverb.h"
#include "fx/Delay.h"
#include "fx/Chorus.h"
#include "fx/EQ.h"
#include "fx/Distortion.h"

class FXChain
{
public:
    FXChain();

    void prepare (double sampleRate, int blockSize);
    void processBlock (juce::AudioBuffer<float>& buffer);
    void reset();

    void updateFromValueTree (juce::AudioProcessorValueTreeState& vts);

    ReverbEffect& getReverb()           { return reverb; }
    DelayEffect& getDelay()             { return delay; }
    ChorusEffect& getChorus()           { return chorus; }
    EQEffect& getEQ()                   { return eq; }
    DistortionEffect& getDistortion()   { return distortion; }

private:
    ReverbEffect     reverb;
    DelayEffect      delay;
    ChorusEffect     chorus;
    EQEffect         eq;
    DistortionEffect distortion;
};

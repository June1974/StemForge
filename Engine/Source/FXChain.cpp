#include "FXChain.h"

FXChain::FXChain() {}

void FXChain::prepare (double sampleRate, int blockSize)
{
    reverb.prepare (sampleRate, blockSize);
    delay.prepare (sampleRate, blockSize);
    chorus.prepare (sampleRate, blockSize);
    eq.prepare (sampleRate, blockSize);
    distortion.prepare (sampleRate, blockSize);
}

void FXChain::processBlock (juce::AudioBuffer<float>& buffer)
{
    reverb.processBlock (buffer);
    delay.processBlock (buffer);
    chorus.processBlock (buffer);
    eq.processBlock (buffer);
    distortion.processBlock (buffer);
}

void FXChain::reset()
{
    reverb.reset();
    delay.reset();
    chorus.reset();
    eq.reset();
    distortion.reset();
}

void FXChain::updateFromValueTree (juce::AudioProcessorValueTreeState& vts)
{
    // Reverb
    if (auto* p = vts.getRawParameterValue ("reverb_size"))    reverb.setRoomSize (p->load());
    if (auto* p = vts.getRawParameterValue ("reverb_damping")) reverb.setDamping (p->load());
    if (auto* p = vts.getRawParameterValue ("reverb_mix"))     reverb.setMix (p->load());

    // Delay
    if (auto* p = vts.getRawParameterValue ("delay_time"))     delay.setDelayTime (p->load());
    if (auto* p = vts.getRawParameterValue ("delay_feedback")) delay.setFeedback (p->load());
    if (auto* p = vts.getRawParameterValue ("delay_mix"))      delay.setMix (p->load());

    // Chorus
    if (auto* p = vts.getRawParameterValue ("chorus_rate"))    chorus.setRate (p->load());
    if (auto* p = vts.getRawParameterValue ("chorus_depth"))   chorus.setDepth (p->load());
    if (auto* p = vts.getRawParameterValue ("chorus_mix"))     chorus.setMix (p->load());

    // EQ
    if (auto* p = vts.getRawParameterValue ("eq_low_gain"))    eq.setLowGain (p->load());
    if (auto* p = vts.getRawParameterValue ("eq_mid_gain"))    eq.setMidGain (p->load());
    if (auto* p = vts.getRawParameterValue ("eq_mid_freq"))    eq.setMidFreq (p->load());
    if (auto* p = vts.getRawParameterValue ("eq_high_gain"))   eq.setHighGain (p->load());

    // Distortion
    if (auto* p = vts.getRawParameterValue ("dist_drive"))     distortion.setDrive (p->load());
    if (auto* p = vts.getRawParameterValue ("dist_mix"))       distortion.setMix (p->load());

    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (vts.getParameter ("dist_type")))
        distortion.setType (p->getIndex());
}

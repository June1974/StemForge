#include "Distortion.h"

DistortionEffect::DistortionEffect() {}

void DistortionEffect::prepare (double /*sampleRate*/, int /*blockSize*/)
{
    prepared = true;
}

void DistortionEffect::processBlock (juce::AudioBuffer<float>& buffer)
{
    if (bypassed || ! prepared)
        return;

    auto numChannels = buffer.getNumChannels();
    auto numSamples  = buffer.getNumSamples();

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            float dry = data[i];
            float wet = processSample (dry);
            data[i] = dry * (1.0f - mix) + wet * mix;
        }
    }
}

void DistortionEffect::reset() {}

void DistortionEffect::setDrive (float amount)
{
    drive = juce::jlimit (0.0f, 1.0f, amount);
}

void DistortionEffect::setMix (float wetDryMix)
{
    mix = juce::jlimit (0.0f, 1.0f, wetDryMix);
}

void DistortionEffect::setType (Type newType)
{
    distType = newType;
}

void DistortionEffect::setType (int typeIndex)
{
    distType = static_cast<Type> (juce::jlimit (0, 3, typeIndex));
}

void DistortionEffect::setBypassed (bool shouldBypass)
{
    bypassed = shouldBypass;
}

float DistortionEffect::processSample (float input) const
{
    float driveAmount = 1.0f + drive * 20.0f;
    float driven = input * driveAmount;

    switch (distType)
    {
        case Type::SoftClip:
            return std::tanh (driven);

        case Type::HardClip:
            return juce::jlimit (-1.0f, 1.0f, driven);

        case Type::Tube:
        {
            // Asymmetric waveshaping for tube-like character
            if (driven >= 0.0f)
                return 1.0f - std::exp (-driven);
            else
                return -(1.0f - std::exp (driven)) * 0.8f;
        }

        case Type::BitCrush:
        {
            // Reduce bit depth based on drive
            float bits = 16.0f - drive * 12.0f; // 16-bit down to 4-bit
            float levels = std::pow (2.0f, bits);
            float crushed = std::round (input * levels) / levels;
            return crushed;
        }

        default:
            return std::tanh (driven);
    }
}

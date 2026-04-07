#include "Voice.h"
#include <cmath>

Voice::Voice()
{
}

void Voice::setSampleRate (double newSampleRate)
{
    sampleRate = newSampleRate;
    ampEnvelope.setSampleRate (newSampleRate);
    filterEnvelope.setSampleRate (newSampleRate);
    pitchEnvelope.setSampleRate (newSampleRate);
    filter.setSampleRate (newSampleRate);
}

void Voice::startNote (int midiNote, float velocity, const juce::AudioBuffer<float>* buffer,
                       int root, double sampleStartOffset)
{
    currentNote = midiNote;
    currentVelocity = velocity;
    rootNote = root;
    sampleData = buffer;
    playbackPosition = sampleStartOffset;
    active = true;

    ampEnvelope.noteOn();
    filterEnvelope.noteOn();
    pitchEnvelope.noteOn();
    filter.reset();

    modPitch = 0.0f;
    modFilterCutoff = 0.0f;
    modFilterReso = 0.0f;
    modVolume = 0.0f;
    modPan = 0.0f;
}

void Voice::stopNote()
{
    ampEnvelope.noteOff();
    filterEnvelope.noteOff();
    pitchEnvelope.noteOff();
}

void Voice::reset()
{
    active = false;
    currentNote = -1;
    currentVelocity = 0.0f;
    playbackPosition = 0.0;
    sampleData = nullptr;
    ampEnvelope.reset();
    filterEnvelope.reset();
    pitchEnvelope.reset();
    filter.reset();
}

void Voice::setADSR (float attack, float decay, float sustain, float release)
{
    ampEnvelope.setParameters (attack, decay, sustain, release);
}

void Voice::setFilterEnvelope (float attack, float decay, float sustain, float release, float amount)
{
    filterEnvelope.setParameters (attack, decay, sustain, release);
    filterEnvelope.setAmount (amount);
}

void Voice::setPitchEnvelope (float attack, float decay, float sustain, float release, float amount)
{
    pitchEnvelope.setParameters (attack, decay, sustain, release);
    pitchEnvelope.setAmount (amount);
}

void Voice::setFilter (FilterEngine::Type type, float cutoff, float resonance)
{
    filter.setType (type);
    baseCutoff = cutoff;
    baseResonance = resonance;
    filter.setCutoff (cutoff);
    filter.setResonance (resonance);
}

void Voice::setPitch (float coarseSemitones, float fineCents)
{
    coarsePitch = coarseSemitones;
    finePitch = fineCents;
}

void Voice::processBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (! active || sampleData == nullptr)
        return;

    auto numOutputChannels = outputBuffer.getNumChannels();
    auto sampleLength = sampleData->getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        if (! ampEnvelope.isActive())
        {
            reset();
            return;
        }

        // Calculate pitch ratio with modulation
        float pitchEnvValue = pitchEnvelope.getNextSample();
        float totalModPitch = modPitch + pitchEnvValue;
        double ratio = PitchShifter::calculateRatio (rootNote, currentNote, coarsePitch, finePitch, totalModPitch);

        // Read sample with interpolation
        if (playbackPosition >= static_cast<double> (sampleLength - 1))
        {
            reset();
            return;
        }

        float sampleL = readSampleInterpolated (0);
        float sampleR = (sampleData->getNumChannels() > 1)
                            ? readSampleInterpolated (1)
                            : sampleL;

        // Apply filter with modulation
        float filterEnvValue = filterEnvelope.getNextSample();
        float modulatedCutoff = baseCutoff + (filterEnvValue * 10000.0f) + (modFilterCutoff * 10000.0f);
        modulatedCutoff = juce::jlimit (20.0f, 20000.0f, modulatedCutoff);
        filter.setModulatedCutoff (modulatedCutoff);

        float modulatedReso = juce::jlimit (0.0f, 1.0f, baseResonance + modFilterReso);
        filter.setResonance (modulatedReso);

        // Apply filter (mono processing, applied to both channels)
        float filteredL = filter.processSample (sampleL);
        float filteredR = filteredL; // Use a copy for stereo if needed
        if (sampleData->getNumChannels() > 1)
        {
            // For simplicity, apply same filter state to both; for true stereo, use two filters
            filteredR = sampleR * (filteredL / (sampleL + 1e-10f)); // ratio-based approximation
            if (std::abs (sampleL) < 1e-10f)
                filteredR = filter.processSample (sampleR);
        }

        // Apply amp envelope and velocity
        float envValue = ampEnvelope.getNextSample();
        float gain = envValue * currentVelocity;
        gain *= (1.0f + modVolume);
        gain = juce::jmax (0.0f, gain);

        // Apply pan
        float pan = juce::jlimit (-1.0f, 1.0f, modPan);
        float panL = std::cos ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
        float panR = std::sin ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);

        int outIdx = startSample + i;

        if (numOutputChannels >= 1)
            outputBuffer.addSample (0, outIdx, filteredL * gain * panL);
        if (numOutputChannels >= 2)
            outputBuffer.addSample (1, outIdx, filteredR * gain * panR);

        playbackPosition += ratio;
    }
}

bool Voice::isActive() const
{
    return active;
}

float Voice::readSampleInterpolated (int channel) const
{
    if (sampleData == nullptr)
        return 0.0f;

    int numChannels = sampleData->getNumChannels();
    if (channel >= numChannels)
        channel = 0;

    int sampleLength = sampleData->getNumSamples();
    int pos0 = static_cast<int> (playbackPosition);
    int pos1 = pos0 + 1;

    if (pos0 < 0 || pos0 >= sampleLength)
        return 0.0f;

    float frac = static_cast<float> (playbackPosition - static_cast<double> (pos0));

    const float* data = sampleData->getReadPointer (channel);
    float s0 = data[pos0];
    float s1 = (pos1 < sampleLength) ? data[pos1] : 0.0f;

    return s0 + frac * (s1 - s0);
}

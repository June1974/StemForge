#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "ADSREnvelope.h"
#include "MultiEnvelope.h"
#include "FilterEngine.h"
#include "LFO.h"
#include "PitchShifter.h"

class Voice
{
public:
    Voice();

    void setSampleRate (double newSampleRate);

    void startNote (int midiNote, float velocity, const juce::AudioBuffer<float>* sampleBuffer,
                    int rootNote, double sampleStartOffset = 0.0);
    void stopNote();
    void reset();

    void setADSR (float attack, float decay, float sustain, float release);
    void setFilterEnvelope (float attack, float decay, float sustain, float release, float amount);
    void setPitchEnvelope (float attack, float decay, float sustain, float release, float amount);
    void setFilter (FilterEngine::Type type, float cutoff, float resonance);
    void setPitch (float coarseSemitones, float fineCents);

    void processBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples);

    bool isActive() const;
    bool isPlayingNote (int midiNote) const { return active && currentNote == midiNote; }
    int getCurrentNote() const { return currentNote; }
    float getVelocity() const { return currentVelocity; }

    // Modulation inputs (set per-block by processor)
    float modPitch       = 0.0f;
    float modFilterCutoff = 0.0f;
    float modFilterReso  = 0.0f;
    float modVolume      = 0.0f;
    float modPan         = 0.0f;

private:
    bool active = false;
    int currentNote = -1;
    float currentVelocity = 0.0f;
    int rootNote = 60;

    double sampleRate = 44100.0;
    double playbackPosition = 0.0;

    const juce::AudioBuffer<float>* sampleData = nullptr;

    ADSREnvelope ampEnvelope;
    MultiEnvelope filterEnvelope;
    MultiEnvelope pitchEnvelope;
    FilterEngine filter;

    float baseCutoff    = 1000.0f;
    float baseResonance = 0.0f;
    float coarsePitch   = 0.0f;
    float finePitch     = 0.0f;

    float readSampleInterpolated (int channel) const;
};

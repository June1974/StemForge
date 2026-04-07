#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <vector>
#include <memory>

#include "Voice.h"

class SampleEngine
{
public:
    static constexpr int kMaxPolyphony = 64;

    struct SampleMapping
    {
        int noteMin      = 0;
        int noteMax      = 127;
        int velocityMin  = 0;
        int velocityMax  = 127;
        int rootNote     = 60;
        int roundRobinGroup = 0;
        juce::String filename;
        std::unique_ptr<juce::AudioBuffer<float>> buffer;
    };

    SampleEngine();
    ~SampleEngine();

    bool loadMapping (const juce::File& mappingJsonFile, const juce::File& samplesDir);

    void setSampleRate (double newSampleRate);
    void setPolyphony (int maxVoices);
    int getPolyphony() const { return polyphony; }

    void noteOn (int midiNote, float velocity);
    void noteOff (int midiNote);
    void allNotesOff();
    void handlePitchWheel (int wheelValue);
    void handleController (int controllerNumber, int controllerValue);
    void handleAftertouch (int noteNumber, int aftertouchValue);
    void handleChannelPressure (int pressure);

    void setADSR (float attack, float decay, float sustain, float release);
    void setFilterEnvelope (float attack, float decay, float sustain, float release, float amount);
    void setPitchEnvelope (float attack, float decay, float sustain, float release, float amount);
    void setFilter (FilterEngine::Type type, float cutoff, float resonance);
    void setPitch (float coarseSemitones, float fineCents);

    void processBlock (juce::AudioBuffer<float>& buffer);

    int getActiveVoiceCount() const;
    float getModWheelValue() const { return modWheelValue; }
    float getPitchBendValue() const { return pitchBendValue; }
    float getAftertouchValue() const { return aftertouchValue; }

private:
    double sampleRate = 44100.0;
    int polyphony = 16;

    std::vector<SampleMapping> mappings;
    std::vector<std::unique_ptr<Voice>> voices;

    juce::AudioFormatManager formatManager;

    // Round-robin state per note
    std::array<int, 128> roundRobinCounters {};

    // MIDI state
    float modWheelValue   = 0.0f;
    float pitchBendValue  = 0.0f;
    float aftertouchValue = 0.0f;

    // Cached parameters
    float cachedAttack   = 0.01f;
    float cachedDecay    = 0.1f;
    float cachedSustain  = 0.7f;
    float cachedRelease  = 0.3f;
    float cachedFilterCutoff = 1000.0f;
    float cachedFilterReso   = 0.0f;
    FilterEngine::Type cachedFilterType = FilterEngine::Type::LowPass;
    float cachedCoarsePitch = 0.0f;
    float cachedFinePitch   = 0.0f;
    float cachedFilterEnvA = 0.01f, cachedFilterEnvD = 0.1f, cachedFilterEnvS = 0.5f, cachedFilterEnvR = 0.3f, cachedFilterEnvAmt = 0.0f;
    float cachedPitchEnvA = 0.01f, cachedPitchEnvD = 0.1f, cachedPitchEnvS = 0.0f, cachedPitchEnvR = 0.1f, cachedPitchEnvAmt = 0.0f;

    const SampleMapping* findBestMapping (int midiNote, int velocity);
    Voice* findFreeVoice();
    Voice* findVoiceToSteal();
};

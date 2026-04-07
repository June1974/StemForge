#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

class ModMatrix
{
public:
    enum class Source
    {
        None = 0,
        LFO1,
        LFO2,
        FilterEnv,
        PitchEnv,
        Velocity,
        Aftertouch,
        ModWheel,
        PitchBend,
        KeyTrack,
        NumSources
    };

    enum class Destination
    {
        None = 0,
        Volume,
        Pan,
        Pitch,
        FilterCutoff,
        FilterReso,
        LFO1Rate,
        LFO1Depth,
        ReverbMix,
        DelayTime,
        SampleStart,
        NumDestinations
    };

    static constexpr int kNumSlots = 8;

    struct Slot
    {
        Source source        = Source::None;
        Destination dest     = Destination::None;
        float amount         = 0.0f;
    };

    struct SourceValues
    {
        float lfo1       = 0.0f;
        float lfo2       = 0.0f;
        float filterEnv  = 0.0f;
        float pitchEnv   = 0.0f;
        float velocity   = 0.0f;
        float aftertouch = 0.0f;
        float modWheel   = 0.0f;
        float pitchBend  = 0.0f;
        float keyTrack   = 0.0f;
    };

    struct DestinationValues
    {
        float volume       = 0.0f;
        float pan          = 0.0f;
        float pitch        = 0.0f;
        float filterCutoff = 0.0f;
        float filterReso   = 0.0f;
        float lfo1Rate     = 0.0f;
        float lfo1Depth    = 0.0f;
        float reverbMix    = 0.0f;
        float delayTime    = 0.0f;
        float sampleStart  = 0.0f;
    };

    ModMatrix();

    void setSlot (int index, Source src, Destination dst, float amount);
    Slot getSlot (int index) const;

    void process (const SourceValues& sources);
    const DestinationValues& getDestinationValues() const { return destValues; }

    void addParameterLayout (juce::AudioProcessorValueTreeState::ParameterLayout& layout);
    void updateFromValueTree (juce::AudioProcessorValueTreeState& vts);

    static juce::String getSourceName (Source s);
    static juce::String getDestinationName (Destination d);

private:
    std::array<Slot, kNumSlots> slots;
    DestinationValues destValues;

    float getSourceValue (Source src, const SourceValues& sources) const;
    void addToDestination (Destination dst, float value);
};

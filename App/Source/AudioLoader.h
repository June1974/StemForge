#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>

class AudioLoader
{
public:
    struct LoadResult
    {
        bool success = false;
        juce::String errorMessage;
        juce::AudioBuffer<float> buffer;
        double sampleRate = 0.0;
        int bitsPerSample = 0;
    };

    AudioLoader();

    LoadResult loadFile (const juce::File& file);

    bool saveRegionToWav (const juce::AudioBuffer<float>& sourceBuffer,
                          double sampleRate,
                          juce::Range<juce::int64> sampleRange,
                          const juce::File& outputFile);

    bool saveBufferToWav (const juce::AudioBuffer<float>& buffer,
                          double sampleRate,
                          const juce::File& outputFile);

    juce::AudioFormatManager& getFormatManager() { return formatManager; }

private:
    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioLoader)
};

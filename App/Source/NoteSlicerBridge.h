#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>

class NoteSlicerBridge
{
public:
    struct SliceInfo
    {
        juce::File file;
        int rootNote       = 60;  // MIDI note number
        int velocityLow    = 0;
        int velocityHigh   = 127;
        double startTime   = 0.0; // seconds in original file
        double endTime     = 0.0;
        juce::String name;
    };

    struct SliceResult
    {
        bool success = false;
        juce::String errorMessage;
        std::vector<SliceInfo> slices;
        juce::File outputDir;
    };

    using CompletionCallback = std::function<void (const SliceResult& result)>;

    NoteSlicerBridge();
    ~NoteSlicerBridge();

    void slice (const juce::File& inputFile,
                const juce::File& outputDir,
                const juce::String& type, // "melodic" or "percussive"
                CompletionCallback callback);

    void cancel();
    bool isRunning() const;

private:
    class SlicerThread : public juce::Thread
    {
    public:
        SlicerThread (const juce::File& input,
                      const juce::File& output,
                      const juce::String& sliceType,
                      CompletionCallback cb);

        void run() override;

    private:
        SliceResult parseJsonResult (const juce::String& json, const juce::File& outDir);

        juce::File inputFile;
        juce::File outputDir;
        juce::String type;
        CompletionCallback completionCallback;
    };

    std::unique_ptr<SlicerThread> thread;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoteSlicerBridge)
};

#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>

class StemSeparator
{
public:
    struct StemPaths
    {
        juce::File vocals;
        juce::File bass;
        juce::File drums;
        juce::File guitar;
        juce::File piano;
        juce::File other;
        juce::File outputDir;
    };

    using ProgressCallback    = std::function<void (float progress)>;
    using CompletionCallback  = std::function<void (const StemPaths& paths)>;

    StemSeparator();
    ~StemSeparator();

    void separate (const juce::File& inputFile,
                   const juce::File& outputDir,
                   ProgressCallback progressCb,
                   CompletionCallback completionCb);

    void cancel();
    bool isRunning() const;

private:
    class SeparationThread : public juce::Thread
    {
    public:
        SeparationThread (const juce::File& input,
                          const juce::File& output,
                          ProgressCallback progress,
                          CompletionCallback completion);

        void run() override;

    private:
        StemPaths parseJsonOutput (const juce::String& jsonStr, const juce::File& outputDir);

        juce::File inputFile;
        juce::File outputDir;
        ProgressCallback progressCallback;
        CompletionCallback completionCallback;
    };

    std::unique_ptr<SeparationThread> thread;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StemSeparator)
};

#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "NoteSlicerBridge.h"

class SamplePreview : public juce::Component,
                      public juce::MidiKeyboardState::Listener
{
public:
    SamplePreview (juce::AudioFormatManager& formatManager,
                   juce::AudioDeviceManager& deviceManager);
    ~SamplePreview() override;

    void loadSlices (const NoteSlicerBridge::SliceResult& result);
    juce::Array<juce::File> getSampleFiles() const;

    void paint (juce::Graphics& g) override;
    void resized() override;

    // MidiKeyboardState::Listener
    void handleNoteOn (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity) override;

private:
    class SampleCell : public juce::Component
    {
    public:
        SampleCell (juce::AudioFormatManager& fmtMgr);

        void setSlice (const NoteSlicerBridge::SliceInfo& info);
        void paint (juce::Graphics& g) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent& e) override;

        NoteSlicerBridge::SliceInfo sliceInfo;
        std::function<void (const NoteSlicerBridge::SliceInfo&)> onClick;

    private:
        juce::AudioThumbnailCache thumbCache { 1 };
        juce::AudioThumbnail thumbnail;
        juce::Label noteLabel;
        juce::Label nameLabel;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleCell)
    };

    void playSample (const NoteSlicerBridge::SliceInfo& info);
    void stopSample();
    juce::String midiNoteToName (int noteNumber) const;

    juce::AudioFormatManager& formatManager;
    juce::AudioDeviceManager& deviceManager;

    std::vector<std::unique_ptr<SampleCell>> sampleCells;
    std::vector<NoteSlicerBridge::SliceInfo> slices;

    juce::Viewport sampleListViewport;
    juce::Component sampleListContent;

    juce::MidiKeyboardState keyboardState;
    juce::MidiKeyboardComponent keyboard;

    juce::AudioTransportSource transportSource;
    juce::AudioSourcePlayer sourcePlayer;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplePreview)
};

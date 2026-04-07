#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "StemSeparator.h"

class StemPanel : public juce::Component
{
public:
    StemPanel (juce::AudioFormatManager& formatManager,
               juce::AudioDeviceManager& deviceManager);
    ~StemPanel() override;

    void loadStems (const StemSeparator::StemPaths& paths);

    void paint (juce::Graphics& g) override;
    void resized() override;

    std::function<void (const juce::File& stemFile, const juce::String& type)> onSliceRequested;

private:
    class StemStrip : public juce::Component
    {
    public:
        StemStrip (const juce::String& name,
                   juce::AudioFormatManager& fmtMgr,
                   juce::AudioDeviceManager& devMgr);
        ~StemStrip() override;

        void loadFile (const juce::File& file);
        void paint (juce::Graphics& g) override;
        void resized() override;

        bool isSoloed() const  { return soloed; }
        bool isMuted() const   { return muted; }
        float getVolume() const { return volume; }
        juce::File getFile() const { return stemFile; }

        std::function<void()> onSoloChanged;
        std::function<void()> onMuteChanged;
        std::function<void (const juce::File&, const juce::String&)> onSliceClicked;

    private:
        void startPlayback();
        void stopPlayback();

        juce::String stemName;
        juce::File stemFile;
        bool soloed = false;
        bool muted  = false;
        float volume = 1.0f;

        juce::AudioThumbnailCache thumbCache { 2 };
        juce::AudioThumbnail thumbnail;
        juce::AudioFormatManager& formatManager;
        juce::AudioDeviceManager& audioDeviceManager;

        juce::AudioTransportSource transportSource;
        juce::AudioSourcePlayer sourcePlayer;
        std::unique_ptr<juce::AudioFormatReaderSource> readerSource;

        juce::ToggleButton soloButton  { "S" };
        juce::ToggleButton muteButton  { "M" };
        juce::Slider volumeSlider;
        juce::TextButton playButton    { "Play" };
        juce::TextButton sliceButton   { "Slice Notes" };
        juce::Label nameLabel;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StemStrip)
    };

    juce::AudioFormatManager& formatManager;
    juce::AudioDeviceManager& deviceManager;

    std::unique_ptr<StemStrip> vocalsStrip;
    std::unique_ptr<StemStrip> bassStrip;
    std::unique_ptr<StemStrip> drumsStrip;
    std::unique_ptr<StemStrip> guitarStrip;
    std::unique_ptr<StemStrip> pianoStrip;
    std::unique_ptr<StemStrip> otherStrip;

    std::vector<StemStrip*> strips;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StemPanel)
};

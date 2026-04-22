#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>

class TransportControls : public juce::Component,
                          private juce::Timer
{
public:
    explicit TransportControls (juce::AudioTransportSource& transport);
    ~TransportControls() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    std::function<void()> onPlay;
    std::function<void()> onPause;
    std::function<void()> onStop;

private:
    void timerCallback() override;
    juce::String formatTime (double seconds) const;

    juce::AudioTransportSource& transportSource;

    juce::TextButton playButton  { "Play" };
    juce::TextButton pauseButton { "Pause" };
    juce::TextButton stopButton  { "Stop" };
    juce::Label timeLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransportControls)
};

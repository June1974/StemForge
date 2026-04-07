#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>

class WaveformDisplay : public juce::Component,
                        public juce::ChangeListener,
                        private juce::Timer
{
public:
    explicit WaveformDisplay (juce::AudioFormatManager& formatManager);
    ~WaveformDisplay() override;

    void setSource (const juce::File& file);
    void setPlayheadPosition (double positionInSeconds);

    juce::Range<juce::int64> getSelectionRange() const;
    void clearSelection();

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    void changeListenerCallback (juce::ChangeBroadcaster* source) override;

    std::function<void()> onSelectionChanged;

private:
    void timerCallback() override;
    double xToTime (float x) const;
    float timeToX (double time) const;
    void drawTimeRuler (juce::Graphics& g, juce::Rectangle<int> area);
    void drawMarker (juce::Graphics& g, float x, int waveTop, int waveBottom,
                     const juce::String& label, juce::Colour colour, bool isStart);
    juce::String formatTimeShort (double seconds) const;

    enum class DragTarget { None, NewSelection, MoveStart, MoveEnd };
    DragTarget hitTestMarker (float x) const;

    juce::AudioThumbnailCache thumbnailCache { 5 };
    juce::AudioThumbnail thumbnail;

    double visibleStartTime = 0.0;
    double visibleEndTime   = 0.0;
    double totalLength      = 0.0;

    // Selection in seconds
    double selectionStart = 0.0;
    double selectionEnd   = 0.0;
    bool hasSelection     = false;

    DragTarget currentDrag = DragTarget::None;

    double playheadPos = 0.0;

    double sampleRate = 44100.0;

    static constexpr int rulerHeight = 22;
    static constexpr float markerWidth = 3.0f;
    static constexpr float markerHandleSize = 12.0f;
    static constexpr float markerHitZone = 8.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplay)
};

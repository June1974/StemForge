#include "WaveformDisplay.h"

WaveformDisplay::WaveformDisplay (juce::AudioFormatManager& formatManager)
    : thumbnail (512, formatManager, thumbnailCache)
{
    thumbnail.addChangeListener (this);
    startTimerHz (30);
}

WaveformDisplay::~WaveformDisplay()
{
    thumbnail.removeChangeListener (this);
    stopTimer();
}

void WaveformDisplay::setSource (const juce::File& file)
{
    thumbnail.setSource (new juce::FileInputSource (file));

    // We need to wait for the thumbnail to load to get the length.
    // Set a reasonable default and it will update in changeListenerCallback.
    totalLength = 0.0;
    visibleStartTime = 0.0;
    visibleEndTime = 0.0;
    hasSelection = false;
    selectionStart = 0.0;
    selectionEnd = 0.0;
    playheadPos = 0.0;

    repaint();
}

void WaveformDisplay::setPlayheadPosition (double positionInSeconds)
{
    playheadPos = positionInSeconds;
    repaint();
}

juce::Range<juce::int64> WaveformDisplay::getSelectionRange() const
{
    if (! hasSelection)
        return {};

    auto startSample = static_cast<juce::int64> (selectionStart * sampleRate);
    auto endSample   = static_cast<juce::int64> (selectionEnd * sampleRate);

    return { startSample, endSample };
}

void WaveformDisplay::clearSelection()
{
    hasSelection = false;
    selectionStart = 0.0;
    selectionEnd = 0.0;
    repaint();
}

void WaveformDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    g.fillAll (juce::Colour (0xFF1A1A2E));

    auto rulerArea = bounds.removeFromTop (rulerHeight);
    auto waveArea  = bounds;

    // Draw time ruler
    drawTimeRuler (g, rulerArea);

    if (thumbnail.getTotalLength() <= 0.0)
    {
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (16.0f));
        g.drawText ("Drop or open an audio file", waveArea, juce::Justification::centred);
        return;
    }

    // Draw waveform
    g.setColour (juce::Colour (0xFF00D4AA));
    thumbnail.drawChannels (g, waveArea, visibleStartTime, visibleEndTime, 1.0f);

    // Draw selection overlay
    if (hasSelection)
    {
        float x1 = timeToX (static_cast<float> (selectionStart));
        float x2 = timeToX (static_cast<float> (selectionEnd));

        if (x1 > x2)
            std::swap (x1, x2);

        g.setColour (juce::Colour (0x440088FF));
        g.fillRect (x1, static_cast<float> (waveArea.getY()),
                    x2 - x1, static_cast<float> (waveArea.getHeight()));

        g.setColour (juce::Colour (0xAA0088FF));
        g.drawVerticalLine (static_cast<int> (x1), static_cast<float> (waveArea.getY()),
                            static_cast<float> (waveArea.getBottom()));
        g.drawVerticalLine (static_cast<int> (x2), static_cast<float> (waveArea.getY()),
                            static_cast<float> (waveArea.getBottom()));
    }

    // Draw playhead
    float playheadX = timeToX (static_cast<float> (playheadPos));
    if (playheadX >= 0 && playheadX <= static_cast<float> (getWidth()))
    {
        g.setColour (juce::Colours::white);
        g.drawVerticalLine (static_cast<int> (playheadX),
                            static_cast<float> (waveArea.getY()),
                            static_cast<float> (waveArea.getBottom()));
    }
}

void WaveformDisplay::resized()
{
    repaint();
}

void WaveformDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isLeftButtonDown())
    {
        isDragging = true;
        selectionStart = xToTime (static_cast<float> (e.x));
        selectionEnd = selectionStart;
        hasSelection = false;
        repaint();
    }
}

void WaveformDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (isDragging)
    {
        selectionEnd = xToTime (static_cast<float> (e.x));
        hasSelection = true;
        repaint();
    }
}

void WaveformDisplay::mouseUp (const juce::MouseEvent& /*e*/)
{
    if (isDragging)
    {
        isDragging = false;

        // Normalize so start < end
        if (selectionStart > selectionEnd)
            std::swap (selectionStart, selectionEnd);

        // If the selection is too small, clear it
        if (selectionEnd - selectionStart < 0.01)
        {
            hasSelection = false;
            selectionStart = 0.0;
            selectionEnd = 0.0;
        }

        if (onSelectionChanged)
            onSelectionChanged();

        repaint();
    }
}

void WaveformDisplay::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (totalLength <= 0.0)
        return;

    double mouseTime = xToTime (static_cast<float> (e.x));
    double visibleDuration = visibleEndTime - visibleStartTime;

    // Zoom factor
    double zoomFactor = 1.0 - (wheel.deltaY * 0.3);
    zoomFactor = juce::jlimit (0.5, 2.0, zoomFactor);

    double newDuration = visibleDuration * zoomFactor;
    newDuration = juce::jlimit (0.05, totalLength, newDuration);

    // Keep the mouse position anchored
    double mouseRatio = (mouseTime - visibleStartTime) / visibleDuration;
    double newStart = mouseTime - mouseRatio * newDuration;

    visibleStartTime = juce::jlimit (0.0, totalLength - newDuration, newStart);
    visibleEndTime = visibleStartTime + newDuration;

    repaint();
}

void WaveformDisplay::changeListenerCallback (juce::ChangeBroadcaster* /*source*/)
{
    totalLength = thumbnail.getTotalLength();

    if (visibleEndTime <= 0.0 || visibleEndTime > totalLength)
    {
        visibleStartTime = 0.0;
        visibleEndTime = totalLength;
    }

    repaint();
}

void WaveformDisplay::timerCallback()
{
    repaint();
}

double WaveformDisplay::xToTime (float x) const
{
    auto waveArea = getLocalBounds().withTrimmedTop (rulerHeight);
    double ratio = static_cast<double> (x - waveArea.getX()) / static_cast<double> (waveArea.getWidth());
    ratio = juce::jlimit (0.0, 1.0, ratio);
    return visibleStartTime + ratio * (visibleEndTime - visibleStartTime);
}

float WaveformDisplay::timeToX (double time) const
{
    auto waveArea = getLocalBounds().withTrimmedTop (rulerHeight);
    double duration = visibleEndTime - visibleStartTime;
    if (duration <= 0.0)
        return 0.0f;

    double ratio = (time - visibleStartTime) / duration;
    return static_cast<float> (waveArea.getX()) + static_cast<float> (ratio * waveArea.getWidth());
}

void WaveformDisplay::drawTimeRuler (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xFF2A2A3E));
    g.fillRect (area);

    double duration = visibleEndTime - visibleStartTime;
    if (duration <= 0.0)
        return;

    // Calculate tick interval based on visible duration
    double tickInterval;
    if (duration < 1.0)         tickInterval = 0.1;
    else if (duration < 5.0)    tickInterval = 0.5;
    else if (duration < 30.0)   tickInterval = 1.0;
    else if (duration < 120.0)  tickInterval = 5.0;
    else if (duration < 300.0)  tickInterval = 10.0;
    else                        tickInterval = 30.0;

    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (10.0f));

    double t = std::ceil (visibleStartTime / tickInterval) * tickInterval;

    while (t <= visibleEndTime)
    {
        float x = timeToX (t);

        g.drawVerticalLine (static_cast<int> (x),
                            static_cast<float> (area.getY() + area.getHeight() / 2),
                            static_cast<float> (area.getBottom()));

        int minutes = static_cast<int> (t) / 60;
        double seconds = t - minutes * 60.0;
        juce::String label;

        if (tickInterval < 1.0)
            label = juce::String::formatted ("%d:%05.2f", minutes, seconds);
        else
            label = juce::String::formatted ("%d:%02d", minutes, static_cast<int> (seconds));

        g.drawText (label,
                    static_cast<int> (x) - 25, area.getY(), 50, area.getHeight() / 2,
                    juce::Justification::centred, false);

        t += tickInterval;
    }
}

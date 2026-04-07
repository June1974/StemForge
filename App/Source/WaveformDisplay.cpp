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
    // No repaint here - the timer handles it at 30Hz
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

    // Draw waveform (dimmed outside selection)
    if (hasSelection)
    {
        float x1 = timeToX (selectionStart);
        float x2 = timeToX (selectionEnd);
        if (x1 > x2) std::swap (x1, x2);

        // Dim waveform outside selection
        g.setColour (juce::Colour (0xFF00D4AA).withAlpha (0.3f));
        thumbnail.drawChannels (g, waveArea, visibleStartTime, visibleEndTime, 1.0f);

        // Bright waveform inside selection
        auto selRect = waveArea.toFloat();
        selRect.setLeft (x1);
        selRect.setRight (x2);
        g.reduceClipRegion (selRect.toNearestInt());
        g.setColour (juce::Colour (0xFF00FFB8));
        thumbnail.drawChannels (g, waveArea, visibleStartTime, visibleEndTime, 1.0f);
        g.resetToDefaultState();

        // Selection overlay tint
        g.setColour (juce::Colour (0x2200AAFF));
        g.fillRect (x1, static_cast<float> (waveArea.getY()),
                    x2 - x1, static_cast<float> (waveArea.getHeight()));
    }
    else
    {
        // Normal waveform when no selection
        g.setColour (juce::Colour (0xFF00D4AA));
        thumbnail.drawChannels (g, waveArea, visibleStartTime, visibleEndTime, 1.0f);
    }

    // Draw IN/OUT markers
    if (hasSelection)
    {
        float x1 = timeToX (selectionStart);
        float x2 = timeToX (selectionEnd);

        drawMarker (g, x1, waveArea.getY(), waveArea.getBottom(), "IN", juce::Colour (0xFF00CC44), true);
        drawMarker (g, x2, waveArea.getY(), waveArea.getBottom(), "OUT", juce::Colour (0xFFFF3333), false);
    }

    // Draw playhead (thick, bright white with glow)
    float playheadX = timeToX (playheadPos);
    if (playheadX >= 0 && playheadX <= static_cast<float> (getWidth()))
    {
        // Glow
        g.setColour (juce::Colour (0x44FFFFFF));
        g.fillRect (playheadX - 2.0f, static_cast<float> (waveArea.getY()),
                    5.0f, static_cast<float> (waveArea.getHeight()));
        // Main line
        g.setColour (juce::Colours::white);
        g.fillRect (playheadX - 0.5f, static_cast<float> (waveArea.getY()),
                    2.0f, static_cast<float> (waveArea.getHeight()));

        // Playhead triangle at top
        juce::Path tri;
        tri.addTriangle (playheadX - 5.0f, static_cast<float> (waveArea.getY()),
                         playheadX + 5.0f, static_cast<float> (waveArea.getY()),
                         playheadX, static_cast<float> (waveArea.getY()) + 8.0f);
        g.setColour (juce::Colours::white);
        g.fillPath (tri);
    }
}

void WaveformDisplay::drawMarker (juce::Graphics& g, float x, int waveTop, int waveBottom,
                                   const juce::String& label, juce::Colour colour, bool isStart)
{
    float top = static_cast<float> (waveTop);
    float bottom = static_cast<float> (waveBottom);

    // Thick vertical line
    g.setColour (colour);
    g.fillRect (x - markerWidth * 0.5f, top, markerWidth, bottom - top);

    // Handle (triangle pointing inward at the top)
    juce::Path handle;
    if (isStart)
    {
        // Triangle pointing right
        handle.addTriangle (x - 1.0f, top,
                            x + markerHandleSize, top,
                            x - 1.0f, top + markerHandleSize);
    }
    else
    {
        // Triangle pointing left
        handle.addTriangle (x + 1.0f, top,
                            x - markerHandleSize, top,
                            x + 1.0f, top + markerHandleSize);
    }
    g.setColour (colour);
    g.fillPath (handle);

    // Label text on the handle
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    if (isStart)
        g.drawText (label, static_cast<int> (x), waveTop, static_cast<int> (markerHandleSize) + 2, 11,
                    juce::Justification::centredLeft, false);
    else
        g.drawText (label, static_cast<int> (x - markerHandleSize) - 2, waveTop, static_cast<int> (markerHandleSize) + 2, 11,
                    juce::Justification::centredRight, false);

    // Time label below the handle
    juce::String timeStr = formatTimeShort (isStart ? selectionStart : selectionEnd);
    g.setColour (colour.brighter (0.3f));
    g.setFont (juce::FontOptions (9.0f));
    if (isStart)
        g.drawText (timeStr, static_cast<int> (x) + 2, waveTop + 13, 50, 10,
                    juce::Justification::centredLeft, false);
    else
        g.drawText (timeStr, static_cast<int> (x) - 52, waveTop + 13, 50, 10,
                    juce::Justification::centredRight, false);
}

juce::String WaveformDisplay::formatTimeShort (double seconds) const
{
    if (seconds < 0.0) seconds = 0.0;
    int mins = static_cast<int> (seconds) / 60;
    double secs = seconds - mins * 60.0;
    return juce::String::formatted ("%d:%05.2f", mins, secs);
}

void WaveformDisplay::resized()
{
    repaint();
}

WaveformDisplay::DragTarget WaveformDisplay::hitTestMarker (float x) const
{
    if (! hasSelection)
        return DragTarget::None;

    float startX = timeToX (selectionStart);
    float endX   = timeToX (selectionEnd);

    if (std::abs (x - startX) < markerHitZone)
        return DragTarget::MoveStart;
    if (std::abs (x - endX) < markerHitZone)
        return DragTarget::MoveEnd;

    return DragTarget::None;
}

void WaveformDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isLeftButtonDown())
        return;

    float mx = static_cast<float> (e.x);

    // Check if clicking on a marker to drag it
    auto target = hitTestMarker (mx);
    if (target != DragTarget::None)
    {
        currentDrag = target;
        return;
    }

    // Otherwise start a new selection
    currentDrag = DragTarget::NewSelection;
    selectionStart = xToTime (mx);
    selectionEnd = selectionStart;
    hasSelection = false;
    repaint();
}

void WaveformDisplay::mouseDrag (const juce::MouseEvent& e)
{
    float mx = static_cast<float> (e.x);
    double t = xToTime (mx);
    t = juce::jlimit (0.0, totalLength, t);

    switch (currentDrag)
    {
        case DragTarget::NewSelection:
            selectionEnd = t;
            hasSelection = true;
            break;

        case DragTarget::MoveStart:
            selectionStart = juce::jmin (t, selectionEnd - 0.01);
            break;

        case DragTarget::MoveEnd:
            selectionEnd = juce::jmax (t, selectionStart + 0.01);
            break;

        default:
            break;
    }

    repaint();
}

void WaveformDisplay::mouseUp (const juce::MouseEvent& /*e*/)
{
    if (currentDrag == DragTarget::None)
        return;

    currentDrag = DragTarget::None;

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

void WaveformDisplay::mouseMove (const juce::MouseEvent& e)
{
    auto target = hitTestMarker (static_cast<float> (e.x));
    if (target == DragTarget::MoveStart || target == DragTarget::MoveEnd)
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    else
        setMouseCursor (juce::MouseCursor::NormalCursor);
}

void WaveformDisplay::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (totalLength <= 0.0)
        return;

    double mouseTime = xToTime (static_cast<float> (e.x));
    double visibleDuration = visibleEndTime - visibleStartTime;

    double zoomFactor = 1.0 - (wheel.deltaY * 0.3);
    zoomFactor = juce::jlimit (0.5, 2.0, zoomFactor);

    double newDuration = visibleDuration * zoomFactor;
    newDuration = juce::jlimit (0.05, totalLength, newDuration);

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

    // Draw selection range in ruler area if active
    if (hasSelection)
    {
        float x1 = timeToX (selectionStart);
        float x2 = timeToX (selectionEnd);
        if (x1 > x2) std::swap (x1, x2);

        g.setColour (juce::Colour (0x3300AAFF));
        g.fillRect (x1, static_cast<float> (area.getY()),
                    x2 - x1, static_cast<float> (area.getHeight()));

        // Selection duration text centered in ruler
        double selDuration = selectionEnd - selectionStart;
        juce::String durStr = formatTimeShort (selDuration);
        g.setColour (juce::Colour (0xFFAADDFF));
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        float center = (x1 + x2) * 0.5f;
        g.drawText (durStr, static_cast<int> (center) - 30, area.getY(), 60, area.getHeight(),
                    juce::Justification::centred, false);
    }
}

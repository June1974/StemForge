#include "TransportControls.h"

TransportControls::TransportControls (juce::AudioTransportSource& transport)
    : transportSource (transport)
{
    playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xFF28A745));
    playButton.onClick = [this]()
    {
        if (onPlay)
            onPlay();
    };
    addAndMakeVisible (playButton);

    pauseButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xFFFFC107));
    pauseButton.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
    pauseButton.onClick = [this]()
    {
        if (onPause)
            onPause();
    };
    addAndMakeVisible (pauseButton);

    stopButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xFFDC3545));
    stopButton.onClick = [this]()
    {
        if (onStop)
            onStop();
    };
    addAndMakeVisible (stopButton);

    timeLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    timeLabel.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    timeLabel.setText ("00:00.000 / 00:00.000", juce::dontSendNotification);
    timeLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (timeLabel);

    startTimerHz (30);
}

TransportControls::~TransportControls()
{
    stopTimer();
}

void TransportControls::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF252535));
}

void TransportControls::resized()
{
    auto area = getLocalBounds().reduced (4);

    playButton.setBounds (area.removeFromLeft (60));
    area.removeFromLeft (4);
    pauseButton.setBounds (area.removeFromLeft (60));
    area.removeFromLeft (4);
    stopButton.setBounds (area.removeFromLeft (60));
    area.removeFromLeft (12);
    timeLabel.setBounds (area);
}

void TransportControls::timerCallback()
{
    double currentPos = transportSource.getCurrentPosition();
    double totalLen   = transportSource.getLengthInSeconds();

    timeLabel.setText (formatTime (currentPos) + " / " + formatTime (totalLen),
                       juce::dontSendNotification);
}

juce::String TransportControls::formatTime (double seconds) const
{
    if (seconds < 0.0)
        seconds = 0.0;

    int mins = static_cast<int> (seconds) / 60;
    double secs = seconds - mins * 60.0;

    return juce::String::formatted ("%02d:%06.3f", mins, secs);
}

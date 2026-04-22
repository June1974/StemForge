#include "StemPanel.h"

//==============================================================================
// StemStrip
//==============================================================================
StemPanel::StemStrip::StemStrip (const juce::String& name,
                                 juce::AudioFormatManager& fmtMgr,
                                 juce::AudioDeviceManager& devMgr)
    : stemName (name),
      thumbnail (256, fmtMgr, thumbCache),
      formatManager (fmtMgr),
      audioDeviceManager (devMgr)
{
    nameLabel.setText (name, juce::dontSendNotification);
    nameLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    nameLabel.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (nameLabel);

    soloButton.setColour (juce::ToggleButton::textColourId, juce::Colours::yellow);
    soloButton.onClick = [this]()
    {
        soloed = soloButton.getToggleState();
        if (onSoloChanged) onSoloChanged();
    };
    addAndMakeVisible (soloButton);

    muteButton.setColour (juce::ToggleButton::textColourId, juce::Colours::red);
    muteButton.onClick = [this]()
    {
        muted = muteButton.getToggleState();
        if (onMuteChanged) onMuteChanged();
    };
    addAndMakeVisible (muteButton);

    volumeSlider.setRange (0.0, 1.0, 0.01);
    volumeSlider.setValue (1.0);
    volumeSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    volumeSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    volumeSlider.onValueChange = [this]()
    {
        volume = static_cast<float> (volumeSlider.getValue());
        transportSource.setGain (volume);
    };
    addAndMakeVisible (volumeSlider);

    playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xFF28A745));
    playButton.onClick = [this]()
    {
        if (transportSource.isPlaying())
            stopPlayback();
        else
            startPlayback();
    };
    addAndMakeVisible (playButton);

    sliceButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xFF6F42C1));
    sliceButton.onClick = [this]()
    {
        if (onSliceClicked && stemFile.existsAsFile())
        {
            juce::String type = (stemName == "Drums") ? "percussive" : "melodic";
            onSliceClicked (stemFile, type);
        }
    };
    addAndMakeVisible (sliceButton);
}

StemPanel::StemStrip::~StemStrip()
{
    stopPlayback();
}

void StemPanel::StemStrip::loadFile (const juce::File& file)
{
    stopPlayback();
    stemFile = file;
    thumbnail.setSource (new juce::FileInputSource (file));
    repaint();
}

void StemPanel::StemStrip::startPlayback()
{
    if (! stemFile.existsAsFile())
        return;

    auto* reader = formatManager.createReaderFor (stemFile);
    if (reader != nullptr)
    {
        readerSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);
        transportSource.setSource (readerSource.get(), 0, nullptr, reader->sampleRate);
        transportSource.setGain (volume);

        audioDeviceManager.addAudioCallback (&sourcePlayer);
        sourcePlayer.setSource (&transportSource);
        transportSource.setPosition (0.0);
        transportSource.start();

        playButton.setButtonText ("Stop");
        playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xFFDC3545));
    }
}

void StemPanel::StemStrip::stopPlayback()
{
    transportSource.stop();
    transportSource.setSource (nullptr);
    sourcePlayer.setSource (nullptr);
    audioDeviceManager.removeAudioCallback (&sourcePlayer);
    readerSource.reset();

    playButton.setButtonText ("Play");
    playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xFF28A745));
}

void StemPanel::StemStrip::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    g.setColour (juce::Colour (0xFF2A2A3E));
    g.fillRoundedRectangle (bounds.toFloat(), 4.0f);

    // Draw mini waveform in the center area
    auto waveArea = bounds.reduced (4);
    waveArea.removeFromLeft (60);   // name
    waveArea.removeFromRight (300); // controls
    waveArea.removeFromTop (2);
    waveArea.removeFromBottom (2);

    if (thumbnail.getTotalLength() > 0.0)
    {
        g.setColour (muted ? juce::Colours::grey : juce::Colour (0xFF00D4AA));
        thumbnail.drawChannels (g, waveArea, 0.0, thumbnail.getTotalLength(), 1.0f);
    }
    else
    {
        g.setColour (juce::Colours::grey.withAlpha (0.3f));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText ("(empty)", waveArea, juce::Justification::centred);
    }

    // Border
    g.setColour (juce::Colour (0xFF444466));
    g.drawRoundedRectangle (bounds.toFloat().reduced (1.0f), 4.0f, 1.0f);
}

void StemPanel::StemStrip::resized()
{
    auto area = getLocalBounds().reduced (4);

    nameLabel.setBounds (area.removeFromLeft (55));
    area.removeFromLeft (4);

    // Right-side controls
    auto controlArea = area.removeFromRight (296);

    soloButton.setBounds (controlArea.removeFromLeft (30));
    controlArea.removeFromLeft (2);
    muteButton.setBounds (controlArea.removeFromLeft (30));
    controlArea.removeFromLeft (4);
    volumeSlider.setBounds (controlArea.removeFromLeft (80));
    controlArea.removeFromLeft (4);
    playButton.setBounds (controlArea.removeFromLeft (50));
    controlArea.removeFromLeft (4);
    sliceButton.setBounds (controlArea.removeFromLeft (88));
}

//==============================================================================
// StemPanel
//==============================================================================
StemPanel::StemPanel (juce::AudioFormatManager& fmtMgr,
                      juce::AudioDeviceManager& devMgr)
    : formatManager (fmtMgr), deviceManager (devMgr)
{
    vocalsStrip = std::make_unique<StemStrip> ("Vocals", formatManager, deviceManager);
    bassStrip   = std::make_unique<StemStrip> ("Bass",   formatManager, deviceManager);
    drumsStrip  = std::make_unique<StemStrip> ("Drums",  formatManager, deviceManager);
    guitarStrip = std::make_unique<StemStrip> ("Guitar", formatManager, deviceManager);
    pianoStrip  = std::make_unique<StemStrip> ("Piano",  formatManager, deviceManager);
    otherStrip  = std::make_unique<StemStrip> ("Other",  formatManager, deviceManager);

    strips = { vocalsStrip.get(), bassStrip.get(), drumsStrip.get(),
               guitarStrip.get(), pianoStrip.get(), otherStrip.get() };

    for (auto* strip : strips)
    {
        addAndMakeVisible (strip);

        strip->onSliceClicked = [this] (const juce::File& file, const juce::String& type)
        {
            if (onSliceRequested)
                onSliceRequested (file, type);
        };

        strip->onSoloChanged = [this]()
        {
            for (auto* s : strips)
                s->repaint();
        };

        strip->onMuteChanged = [this]()
        {
            for (auto* s : strips)
                s->repaint();
        };
    }
}

StemPanel::~StemPanel() = default;

void StemPanel::loadStems (const StemSeparator::StemPaths& paths)
{
    if (paths.vocals.existsAsFile()) vocalsStrip->loadFile (paths.vocals);
    if (paths.bass.existsAsFile())   bassStrip->loadFile (paths.bass);
    if (paths.drums.existsAsFile())  drumsStrip->loadFile (paths.drums);
    if (paths.guitar.existsAsFile()) guitarStrip->loadFile (paths.guitar);
    if (paths.piano.existsAsFile())  pianoStrip->loadFile (paths.piano);
    if (paths.other.existsAsFile())  otherStrip->loadFile (paths.other);

    repaint();
}

void StemPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF1E1E2E));
}

void StemPanel::resized()
{
    auto area = getLocalBounds().reduced (4);
    int stripHeight = area.getHeight() / static_cast<int> (strips.size());

    for (auto* strip : strips)
    {
        strip->setBounds (area.removeFromTop (stripHeight).reduced (0, 2));
    }
}

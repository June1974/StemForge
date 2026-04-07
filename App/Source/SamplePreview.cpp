#include "SamplePreview.h"

//==============================================================================
// SampleCell
//==============================================================================
SamplePreview::SampleCell::SampleCell (juce::AudioFormatManager& fmtMgr)
    : thumbnail (128, fmtMgr, thumbCache)
{
    noteLabel.setColour (juce::Label::textColourId, juce::Colours::cyan);
    noteLabel.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    noteLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (noteLabel);

    nameLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    nameLabel.setFont (juce::FontOptions (10.0f));
    nameLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (nameLabel);
}

void SamplePreview::SampleCell::setSlice (const NoteSlicerBridge::SliceInfo& info)
{
    sliceInfo = info;

    if (info.file.existsAsFile())
        thumbnail.setSource (new juce::FileInputSource (info.file));

    // Convert MIDI note to name
    static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int octave = (info.rootNote / 12) - 1;
    juce::String noteName = juce::String (noteNames[info.rootNote % 12]) + juce::String (octave);

    noteLabel.setText (noteName, juce::dontSendNotification);
    nameLabel.setText (info.name, juce::dontSendNotification);

    repaint();
}

void SamplePreview::SampleCell::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    g.setColour (juce::Colour (0xFF2A2A3E));
    g.fillRoundedRectangle (bounds.toFloat(), 4.0f);

    // Draw mini waveform
    auto waveArea = bounds.reduced (4);
    waveArea.removeFromTop (16);
    waveArea.removeFromBottom (16);

    if (thumbnail.getTotalLength() > 0.0)
    {
        g.setColour (juce::Colour (0xFF00D4AA));
        thumbnail.drawChannels (g, waveArea, 0.0, thumbnail.getTotalLength(), 1.0f);
    }

    // Velocity range
    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (9.0f));
    g.drawText ("Vel: " + juce::String (sliceInfo.velocityLow) + "-" + juce::String (sliceInfo.velocityHigh),
                bounds.removeFromBottom (14).reduced (4, 0),
                juce::Justification::centredRight, false);

    // Border
    g.setColour (juce::Colour (0xFF444466));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4.0f, 1.0f);
}

void SamplePreview::SampleCell::resized()
{
    auto area = getLocalBounds().reduced (4);
    noteLabel.setBounds (area.removeFromTop (14));
    area.removeFromBottom (14); // velocity range
    nameLabel.setBounds (area.removeFromBottom (14));
}

void SamplePreview::SampleCell::mouseDown (const juce::MouseEvent& /*e*/)
{
    if (onClick)
        onClick (sliceInfo);
}

//==============================================================================
// SamplePreview
//==============================================================================
SamplePreview::SamplePreview (juce::AudioFormatManager& fmtMgr,
                              juce::AudioDeviceManager& devMgr)
    : formatManager (fmtMgr),
      deviceManager (devMgr),
      keyboard (keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    keyboardState.addListener (this);

    sampleListViewport.setViewedComponent (&sampleListContent, false);
    sampleListViewport.setScrollBarsShown (true, false);
    addAndMakeVisible (sampleListViewport);

    keyboard.setAvailableRange (21, 108);
    keyboard.setOctaveForMiddleC (4);
    addAndMakeVisible (keyboard);
}

SamplePreview::~SamplePreview()
{
    stopSample();
    keyboardState.removeListener (this);
}

void SamplePreview::loadSlices (const NoteSlicerBridge::SliceResult& result)
{
    slices = result.slices;
    sampleCells.clear();

    for (auto& slice : slices)
    {
        auto cell = std::make_unique<SampleCell> (formatManager);
        cell->setSlice (slice);
        cell->onClick = [this] (const NoteSlicerBridge::SliceInfo& info)
        {
            playSample (info);
        };
        sampleListContent.addAndMakeVisible (cell.get());
        sampleCells.push_back (std::move (cell));
    }

    resized();
    repaint();
}

juce::Array<juce::File> SamplePreview::getSampleFiles() const
{
    juce::Array<juce::File> files;
    for (auto& slice : slices)
        files.add (slice.file);
    return files;
}

void SamplePreview::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF1E1E2E));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("Sample Preview", getLocalBounds().removeFromTop (24).reduced (8, 0),
                juce::Justification::centredLeft);
}

void SamplePreview::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (24); // title

    keyboard.setBounds (area.removeFromBottom (60));

    sampleListViewport.setBounds (area);

    // Layout sample cells in a grid
    constexpr int cellWidth  = 100;
    constexpr int cellHeight = 90;
    constexpr int padding    = 4;

    int cols = juce::jmax (1, area.getWidth() / (cellWidth + padding));
    int rows = (static_cast<int> (sampleCells.size()) + cols - 1) / cols;

    sampleListContent.setSize (area.getWidth(),
                               juce::jmax (area.getHeight(), rows * (cellHeight + padding)));

    for (int i = 0; i < static_cast<int> (sampleCells.size()); ++i)
    {
        int col = i % cols;
        int row = i / cols;
        sampleCells[static_cast<size_t> (i)]->setBounds (
            col * (cellWidth + padding) + padding,
            row * (cellHeight + padding) + padding,
            cellWidth, cellHeight);
    }
}

void SamplePreview::handleNoteOn (juce::MidiKeyboardState* /*source*/,
                                  int /*midiChannel*/, int midiNoteNumber, float /*velocity*/)
{
    // Find the slice mapped to this note
    for (auto& slice : slices)
    {
        if (slice.rootNote == midiNoteNumber)
        {
            playSample (slice);
            return;
        }
    }
}

void SamplePreview::handleNoteOff (juce::MidiKeyboardState* /*source*/,
                                   int /*midiChannel*/, int /*midiNoteNumber*/, float /*velocity*/)
{
    // Could implement note-off behavior here if needed
}

void SamplePreview::playSample (const NoteSlicerBridge::SliceInfo& info)
{
    stopSample();

    if (! info.file.existsAsFile())
        return;

    auto* reader = formatManager.createReaderFor (info.file);
    if (reader == nullptr)
        return;

    readerSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);
    transportSource.setSource (readerSource.get(), 0, nullptr, reader->sampleRate);

    deviceManager.addAudioCallback (&sourcePlayer);
    sourcePlayer.setSource (&transportSource);
    transportSource.setPosition (0.0);
    transportSource.start();
}

void SamplePreview::stopSample()
{
    transportSource.stop();
    transportSource.setSource (nullptr);
    sourcePlayer.setSource (nullptr);
    deviceManager.removeAudioCallback (&sourcePlayer);
    readerSource.reset();
}

juce::String SamplePreview::midiNoteToName (int noteNumber) const
{
    static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int octave = (noteNumber / 12) - 1;
    return juce::String (noteNames[noteNumber % 12]) + juce::String (octave);
}

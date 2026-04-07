#include "MainWindow.h"

//==============================================================================
// MainWindow
//==============================================================================
MainWindow::MainWindow (const juce::String& name)
    : DocumentWindow (name,
                      juce::Desktop::getInstance().getDefaultLookAndFeel()
                          .findColour (juce::ResizableWindow::backgroundColourId),
                      DocumentWindow::allButtons)
{
    setUsingNativeTitleBar (true);
    setContentOwned (new MainContentComponent(), true);
    setResizable (true, true);
    centreWithSize (1200, 800);
    setVisible (true);
}

void MainWindow::closeButtonPressed()
{
    juce::JUCEApplication::getInstance()->systemRequestedQuit();
}

//==============================================================================
// MainContentComponent
//==============================================================================
MainContentComponent::MainContentComponent()
{
    // Audio device setup
    auto result = deviceManager.initialiseWithDefaultDevices (0, 2);
    if (result.isNotEmpty())
        juce::Logger::writeToLog ("Audio device init error: " + result);

    deviceManager.addAudioCallback (&audioSourcePlayer);
    audioSourcePlayer.setSource (&transportSource);

    // Menu bar
    menuBar = std::make_unique<juce::MenuBarComponent> (this);
    addAndMakeVisible (*menuBar);

    // Waveform display
    waveformDisplay = std::make_unique<WaveformDisplay> (audioLoader.getFormatManager());
    addAndMakeVisible (*waveformDisplay);

    // Transport controls
    transportControls = std::make_unique<TransportControls> (transportSource);
    addAndMakeVisible (*transportControls);

    playbackMonitor = std::make_unique<SelectionPlaybackMonitor> (*this);

    transportControls->onPlay = [this]()
    {
        if (readerSource != nullptr)
        {
            auto sel = waveformDisplay->getSelectionRange();
            if (! sel.isEmpty() && currentSampleRate > 0)
            {
                selectionStartSec = sel.getStart() / currentSampleRate;
                selectionEndSec   = sel.getEnd() / currentSampleRate;
                playingSelection  = true;
                transportSource.setPosition (selectionStartSec);
                transportSource.start();
                playbackMonitor->startTimerHz (30);
            }
            else
            {
                playingSelection = false;
                transportSource.setPosition (0.0);
                transportSource.start();
            }
        }
    };

    transportControls->onStop = [this]()
    {
        transportSource.stop();
        playbackMonitor->stopTimer();
        playingSelection = false;
        if (currentSampleRate > 0)
        {
            auto sel = waveformDisplay->getSelectionRange();
            if (! sel.isEmpty())
                transportSource.setPosition (sel.getStart() / currentSampleRate);
            else
                transportSource.setPosition (0.0);
        }
    };

    transportControls->onPause = [this]()
    {
        transportSource.stop();
        playbackMonitor->stopTimer();
    };

    // Separate button (only visible after file loaded)
    separateButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff4CAF50));
    separateButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    separateButton.onClick = [this] { startSeparation(); };
    addChildComponent (separateButton);

    // Stem separator
    stemSeparator = std::make_unique<StemSeparator>();

    // Stem panel (shown after separation)
    stemPanel = std::make_unique<StemPanel> (audioLoader.getFormatManager(), deviceManager);
    addChildComponent (*stemPanel);

    // Sample preview (shown when building VST3 for a stem)
    samplePreview = std::make_unique<SamplePreview> (audioLoader.getFormatManager(), deviceManager);
    addChildComponent (*samplePreview);

    // Skin editor (shown when building VST3)
    skinEditor = std::make_unique<SkinEditor>();
    addChildComponent (*skinEditor);

    // Export panel (shown when building VST3)
    exportPanel = std::make_unique<ExportPanel>();
    exportPanel->setSkinEditor (skinEditor.get());
    exportPanel->onBuildComplete = [this] (bool success, const juce::String& message)
    {
        if (success)
        {
            updateStatusBar ("VST3 built: " + message);
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                "VST3 Created!", "Your VST3 instrument has been built:\n" + message
                + "\n\nYou can load it in Cubase or Studio One.");
        }
        else
            updateStatusBar ("Build failed: " + message);
    };
    addChildComponent (*exportPanel);

    // Status bar
    statusBar.setColour (juce::Label::backgroundColourId, juce::Colour (0xFF2D2D2D));
    statusBar.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    statusBar.setFont (juce::FontOptions (14.0f));
    statusBar.setText ("Open a WAV or MP3 file to begin  (File > Open)", juce::dontSendNotification);
    statusBar.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (statusBar);

    setSize (1200, 800);
}

MainContentComponent::~MainContentComponent()
{
    transportSource.setSource (nullptr);
    audioSourcePlayer.setSource (nullptr);
    deviceManager.removeAudioCallback (&audioSourcePlayer);
}

void MainContentComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF1E1E1E));

    // Instructions when no file loaded
    if (appState == AppState::Empty)
    {
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (20.0f));
        g.drawText ("Open an audio file to start (File > Open Audio File)",
                     getLocalBounds().reduced (40), juce::Justification::centred);
    }
}

void MainContentComponent::resized()
{
    auto area = getLocalBounds();

    menuBar->setBounds (area.removeFromTop (25));
    statusBar.setBounds (area.removeFromBottom (24));

    // Waveform + transport (top section)
    auto waveformHeight = (appState == AppState::StemsSeparated || appState == AppState::BuildingVST3) ? 150 : 250;
    auto topSection = area.removeFromTop (waveformHeight);

    auto transportRow = topSection.removeFromBottom (40);
    waveformDisplay->setBounds (topSection);

    // Transport + Separate button on same row
    if (separateButton.isVisible())
    {
        separateButton.setBounds (transportRow.removeFromRight (180).reduced (4));
    }
    transportControls->setBounds (transportRow);

    // Stem panel (middle - takes up space after separation)
    if (stemPanel->isVisible())
    {
        auto stemHeight = (appState == AppState::BuildingVST3) ? 200 : area.getHeight();
        stemPanel->setBounds (area.removeFromTop (stemHeight));
    }

    // VST3 Build panels (bottom - only when building)
    if (appState == AppState::BuildingVST3)
    {
        auto buildArea = area;
        auto leftHalf = buildArea.removeFromLeft (buildArea.getWidth() / 2);

        // Left: sample preview
        if (samplePreview->isVisible())
            samplePreview->setBounds (leftHalf);

        // Right: skin editor on top, export on bottom
        if (skinEditor->isVisible())
            skinEditor->setBounds (buildArea.removeFromTop (buildArea.getHeight() / 2));
        if (exportPanel->isVisible())
            exportPanel->setBounds (buildArea);
    }
}

juce::StringArray MainContentComponent::getMenuBarNames()
{
    return { "File" };
}

juce::PopupMenu MainContentComponent::getMenuForIndex (int menuIndex, const juce::String&)
{
    juce::PopupMenu menu;

    if (menuIndex == 0)
    {
        menu.addItem (1, "Open Audio File...");
        menu.addSeparator();
        menu.addItem (2, "Exit");
    }

    return menu;
}

void MainContentComponent::menuItemSelected (int menuItemID, int)
{
    switch (menuItemID)
    {
        case 1: openFile(); break;
        case 2: juce::JUCEApplication::getInstance()->systemRequestedQuit(); break;
        default: break;
    }
}

void MainContentComponent::openFile()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Select an audio file...",
        juce::File{},
        "*.wav;*.mp3");

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file == juce::File{})
                return;

            auto loadResult = audioLoader.loadFile (file);
            if (loadResult.success)
            {
                currentFile = file;
                currentBuffer = std::move (loadResult.buffer);
                currentSampleRate = loadResult.sampleRate;

                // Display waveform
                waveformDisplay->setSource (file);

                // Set up transport
                auto* reader = audioLoader.getFormatManager().createReaderFor (file);
                if (reader != nullptr)
                {
                    readerSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);
                    transportSource.setSource (readerSource.get(), 0, nullptr, reader->sampleRate);
                }

                // Show separate button, hide everything else
                appState = AppState::FileLoaded;
                separateButton.setVisible (true);
                stemPanel->setVisible (false);
                samplePreview->setVisible (false);
                skinEditor->setVisible (false);
                exportPanel->setVisible (false);

                resized();
                updateStatusBar ("Loaded: " + file.getFileName()
                    + "  |  Select a region on the waveform, then click 'Separate Instruments'");
            }
            else
            {
                juce::AlertWindow::showMessageBoxAsync (
                    juce::MessageBoxIconType::WarningIcon,
                    "Load Error",
                    "Could not load audio file:\n" + loadResult.errorMessage);
            }
        });
}

void MainContentComponent::startSeparation()
{
    if (currentFile == juce::File{})
        return;

    // Warn if no selection
    {
        auto sel = waveformDisplay->getSelectionRange();
        if (sel.isEmpty())
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                "No Selection",
                "Please drag on the waveform to select the region you want to isolate first.");
            return;
        }
    }

    appState = AppState::Separating;
    separateButton.setEnabled (false);
    separateButton.setButtonText ("Separating...");

    // Create temp output dir
    juce::File tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("StemForge_" + juce::String (juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    juce::File inputFile = currentFile;

    // If there is a selection, export only that region
    auto selRange = waveformDisplay->getSelectionRange();
    if (! selRange.isEmpty())
    {
        inputFile = tempDir.getChildFile ("selection.wav");
        bool saved = audioLoader.saveRegionToWav (currentBuffer, currentSampleRate, selRange, inputFile);
        juce::Logger::writeToLog ("Selection saved: " + juce::String (saved ? "YES" : "NO")
            + " path: " + inputFile.getFullPathName()
            + " exists: " + juce::String (inputFile.existsAsFile() ? "YES" : "NO")
            + " size: " + juce::String (inputFile.getSize()));
        updateStatusBar ("Separating selected region... (this may take several minutes on CPU)");
    }
    else
    {
        updateStatusBar ("Separating full track... (this may take several minutes on CPU)");
    }

    stemSeparator->separate (inputFile, tempDir,
        [this] (float progress)
        {
            juce::MessageManager::callAsync ([this, progress]()
            {
                updateStatusBar ("Separating... " + juce::String (int (progress * 100)) + "%");
            });
        },
        [this] (const StemSeparator::StemPaths& paths)
        {
            juce::MessageManager::callAsync ([this, paths]()
            {
                onStemsSeparated (paths);
            });
        });
}

void MainContentComponent::onStemsSeparated (const StemSeparator::StemPaths& paths)
{
    separateButton.setEnabled (true);
    separateButton.setButtonText ("Separate Instruments");

    if (paths.vocals.existsAsFile() || paths.bass.existsAsFile()
        || paths.drums.existsAsFile() || paths.guitar.existsAsFile()
        || paths.piano.existsAsFile() || paths.other.existsAsFile())
    {
        appState = AppState::StemsSeparated;

        stemPanel->loadStems (paths);
        stemPanel->setVisible (true);

        // When user clicks "Build VST3" on a stem strip
        stemPanel->onSliceRequested = [this] (const juce::File& stemFile, const juce::String& type)
        {
            showBuildVST3Panel (stemFile, stemFile.getFileNameWithoutExtension());
        };

        resized();
        updateStatusBar ("Separation complete! Listen to each stem, then click 'Slice Notes' to build a VST3.");
    }
    else
    {
        appState = AppState::FileLoaded;
        auto logFile = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                           .getSiblingFile ("StemForge_debug.log");
        updateStatusBar ("Separation failed. Check log: " + logFile.getFullPathName());
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
            "Separation Failed",
            "Could not separate stems.\n\n"
            "Check debug log:\n" + logFile.getFullPathName() + "\n\n"
            "Make sure Python and Demucs are installed:\n"
            "  pip install demucs torch librosa soundfile");
    }
}

void MainContentComponent::showBuildVST3Panel (const juce::File& stemFile, const juce::String& stemName)
{
    currentStemFile = stemFile;
    currentStemName = stemName;
    appState = AppState::BuildingVST3;

    updateStatusBar ("Slicing notes for " + stemName + "...");

    // Determine type: drums = percussive, everything else = melodic
    juce::String sliceType = (stemName.containsIgnoreCase ("drum")) ? "percussive" : "melodic";

    auto slicerBridge = std::make_shared<NoteSlicerBridge>();
    juce::File outputDir = stemFile.getParentDirectory().getChildFile (stemName + "_slices");
    outputDir.createDirectory();

    slicerBridge->slice (stemFile, outputDir, sliceType,
        [this, slicerBridge, stemName, outputDir] (const NoteSlicerBridge::SliceResult& result)
        {
            juce::MessageManager::callAsync ([this, result, stemName, outputDir]()
            {
                if (result.success && ! result.slices.empty())
                {
                    samplePreview->loadSlices (result);
                    samplePreview->setVisible (true);

                    exportPanel->setSamplesDirectory (outputDir);
                    exportPanel->setVisible (true);

                    skinEditor->setVisible (true);

                    resized();
                    updateStatusBar (stemName + ": " + juce::String (result.slices.size())
                        + " samples detected. Customize the skin and click 'Build VST3'.");
                }
                else
                {
                    updateStatusBar ("Note slicing failed for " + stemName + ": " + result.errorMessage);
                    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                        "Slicing Failed", "Could not detect notes in " + stemName + ".\n" + result.errorMessage);

                    // Still allow building without slicing
                    exportPanel->setSamplesDirectory (currentStemFile.getParentDirectory());
                    exportPanel->setVisible (true);
                    skinEditor->setVisible (true);
                    resized();
                }
            });
        });
}

void MainContentComponent::updateStatusBar (const juce::String& message)
{
    statusBar.setText (message, juce::dontSendNotification);
}

void MainContentComponent::SelectionPlaybackMonitor::timerCallback()
{
    // Update playhead on waveform
    double pos = owner.transportSource.getCurrentPosition();
    owner.waveformDisplay->setPlayheadPosition (pos);

    // Stop at end of selection
    if (owner.playingSelection && pos >= owner.selectionEndSec)
    {
        owner.transportSource.stop();
        owner.transportSource.setPosition (owner.selectionStartSec);
        owner.playingSelection = false;
        stopTimer();
    }
}

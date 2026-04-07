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

    transportControls->onPlay = [this]()
    {
        if (readerSource != nullptr)
        {
            auto sel = waveformDisplay->getSelectionRange();
            if (! sel.isEmpty())
            {
                double startSec = sel.getStart() / currentSampleRate;
                transportSource.setPosition (startSec);
            }
            transportSource.start();
        }
    };

    transportControls->onStop = [this]()
    {
        transportSource.stop();
        transportSource.setPosition (0.0);
    };

    transportControls->onPause = [this]()
    {
        transportSource.stop();
    };

    // Stem separator
    stemSeparator = std::make_unique<StemSeparator>();

    // Stem panel (initially hidden)
    stemPanel = std::make_unique<StemPanel> (audioLoader.getFormatManager(), deviceManager);
    addChildComponent (*stemPanel);

    // Sample preview
    samplePreview = std::make_unique<SamplePreview> (audioLoader.getFormatManager(), deviceManager);
    addChildComponent (*samplePreview);

    // Skin editor
    skinEditor = std::make_unique<SkinEditor>();
    addChildComponent (*skinEditor);

    // Export panel
    exportPanel = std::make_unique<ExportPanel>();
    addAndMakeVisible (*exportPanel);

    exportPanel->onBuild = [this] (const ExportPanel::ExportSettings& settings)
    {
        if (stemPanel == nullptr)
            return;

        auto skinSettings = skinEditor->getSkinSettings();

        VST3Builder builder;
        VST3Builder::BuildConfig config;
        config.instrumentName = settings.instrumentName;
        config.vendorName     = settings.vendorName;
        config.category       = settings.category;
        config.outputDir      = settings.outputDir;
        config.installToSystem = settings.installToSystem;
        config.backgroundImage = skinSettings.backgroundImage;
        config.logoImage       = skinSettings.logoImage;
        config.knobColour      = skinSettings.knobColour;
        config.sliderColour    = skinSettings.sliderColour;
        config.textColour      = skinSettings.textColour;

        // Gather sample files from the sample preview
        if (samplePreview->isVisible())
            config.sampleFiles = samplePreview->getSampleFiles();

        auto result = builder.build (config);

        if (result.success)
        {
            updateStatusBar ("VST3 built successfully: " + result.outputPath.getFullPathName());
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                "Build Complete",
                "VST3 bundle created at:\n" + result.outputPath.getFullPathName());
        }
        else
        {
            updateStatusBar ("Build failed: " + result.errorMessage);
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                "Build Failed", result.errorMessage);
        }
    };

    // Status bar
    statusBar.setColour (juce::Label::backgroundColourId, juce::Colour (0xFF2D2D2D));
    statusBar.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    statusBar.setFont (juce::FontOptions (14.0f));
    statusBar.setText ("Ready", juce::dontSendNotification);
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
}

void MainContentComponent::resized()
{
    auto area = getLocalBounds();

    menuBar->setBounds (area.removeFromTop (25));
    statusBar.setBounds (area.removeFromBottom (24));

    auto topSection = area.removeFromTop (area.getHeight() / 3);
    transportControls->setBounds (topSection.removeFromBottom (40));
    waveformDisplay->setBounds (topSection);

    if (stemPanel->isVisible())
    {
        auto middleSection = area.removeFromTop (area.getHeight() / 2);
        stemPanel->setBounds (middleSection);
    }

    // Bottom panels split horizontally
    auto bottomArea = area;
    int panelCount = 0;
    if (samplePreview->isVisible()) panelCount++;
    if (skinEditor->isVisible()) panelCount++;
    panelCount++; // export panel always visible

    int panelWidth = panelCount > 0 ? bottomArea.getWidth() / panelCount : bottomArea.getWidth();

    if (samplePreview->isVisible())
        samplePreview->setBounds (bottomArea.removeFromLeft (panelWidth));

    if (skinEditor->isVisible())
        skinEditor->setBounds (bottomArea.removeFromLeft (panelWidth));

    exportPanel->setBounds (bottomArea);
}

juce::StringArray MainContentComponent::getMenuBarNames()
{
    return { "File" };
}

juce::PopupMenu MainContentComponent::getMenuForIndex (int menuIndex, const juce::String& /*menuName*/)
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

void MainContentComponent::menuItemSelected (int menuItemID, int /*topLevelMenuIndex*/)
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
                onFileLoaded (file, loadResult.buffer, loadResult.sampleRate);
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

void MainContentComponent::onFileLoaded (const juce::File& file, juce::AudioBuffer<float>& buffer, double sampleRate)
{
    currentFile = file;
    currentBuffer = std::move (buffer);
    currentSampleRate = sampleRate;

    // Display waveform
    waveformDisplay->setSource (file);

    // Set up transport
    auto* reader = audioLoader.getFormatManager().createReaderFor (file);
    if (reader != nullptr)
    {
        readerSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);
        transportSource.setSource (readerSource.get(), 0, nullptr, reader->sampleRate);
    }

    // Reset UI
    stemPanel->setVisible (false);
    samplePreview->setVisible (false);
    skinEditor->setVisible (false);

    updateStatusBar ("Loaded: " + file.getFileName()
        + " | " + juce::String (currentSampleRate, 0) + " Hz"
        + " | " + juce::String (currentBuffer.getNumSamples() / currentSampleRate, 2) + " sec");

    // Launch stem separation
    juce::File tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("StemForge_" + juce::String (juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    juce::File inputFile = file;

    // If there is a selection, export it first
    auto sel = waveformDisplay->getSelectionRange();
    if (! sel.isEmpty())
    {
        inputFile = tempDir.getChildFile ("selection.wav");
        audioLoader.saveRegionToWav (currentBuffer, currentSampleRate, sel, inputFile);
    }

    updateStatusBar ("Separating stems...");

    stemSeparator->separate (inputFile, tempDir,
        [this] (float progress)
        {
            juce::MessageManager::callAsync ([this, progress]()
            {
                updateStatusBar ("Separating stems... " + juce::String (int (progress * 100)) + "%");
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
    if (paths.vocals.existsAsFile())
    {
        stemPanel->loadStems (paths);
        stemPanel->setVisible (true);
        skinEditor->setVisible (true);

        // Set up note slicing for each stem
        stemPanel->onSliceRequested = [this] (const juce::File& stemFile, const juce::String& type)
        {
            updateStatusBar ("Slicing notes for " + stemFile.getFileNameWithoutExtension() + "...");

            auto slicerBridge = std::make_shared<NoteSlicerBridge>();
            juce::File outputDir = stemFile.getParentDirectory().getChildFile (
                stemFile.getFileNameWithoutExtension() + "_slices");
            outputDir.createDirectory();

            slicerBridge->slice (stemFile, outputDir, type,
                [this, slicerBridge] (const NoteSlicerBridge::SliceResult& result)
                {
                    juce::MessageManager::callAsync ([this, result]()
                    {
                        if (result.success && ! result.slices.empty())
                        {
                            samplePreview->loadSlices (result);
                            samplePreview->setVisible (true);
                            resized();
                            updateStatusBar ("Notes sliced: " + juce::String (result.slices.size()) + " samples found");
                        }
                        else
                        {
                            updateStatusBar ("Note slicing failed: " + result.errorMessage);
                        }
                    });
                });
        };

        resized();
        updateStatusBar ("Stems separated successfully");
    }
    else
    {
        updateStatusBar ("Stem separation failed");
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
            "Separation Failed", "Could not separate stems. Check that Python and Demucs are installed.");
    }
}

void MainContentComponent::onNotesSliced (const juce::File& /*stemFile*/, const NoteSlicerBridge::SliceResult& result)
{
    if (result.success)
    {
        samplePreview->loadSlices (result);
        samplePreview->setVisible (true);
        resized();
    }
}

void MainContentComponent::updateStatusBar (const juce::String& message)
{
    statusBar.setText (message, juce::dontSendNotification);
}

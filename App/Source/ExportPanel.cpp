#include "ExportPanel.h"

ExportPanel::ExportPanel()
{
    addAndMakeVisible (instrumentNameLabel);
    instrumentNameEditor.setText ("My Instrument");
    addAndMakeVisible (instrumentNameEditor);

    addAndMakeVisible (vendorNameLabel);
    vendorNameEditor.setText ("StemForge");
    addAndMakeVisible (vendorNameEditor);

    addAndMakeVisible (categoryLabel);
    categoryCombo.addItem ("Instrument", 1);
    categoryCombo.addItem ("Synth", 2);
    categoryCombo.addItem ("Sampler", 3);
    categoryCombo.addItem ("Drum", 4);
    categoryCombo.addItem ("Other", 5);
    categoryCombo.setSelectedId (3);
    addAndMakeVisible (categoryCombo);

    addAndMakeVisible (outputDirLabel);
    addAndMakeVisible (outputDirButton);
    addAndMakeVisible (outputDirPathLabel);
    outputDirButton.onClick = [this] { chooseOutputDir(); };

    addAndMakeVisible (installToSystemToggle);

    buildButton.onClick = [this] { startBuild(); };
    addAndMakeVisible (buildButton);

    progressBar.setVisible (false);
    addAndMakeVisible (progressBar);

    setSize (400, 280);
}

ExportPanel::~ExportPanel() = default;

void ExportPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e2e));
    g.setColour (juce::Colour (0xff313244));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (2), 6.0f, 1.0f);
}

void ExportPanel::resized()
{
    auto bounds = getLocalBounds().reduced (10);
    auto row = [&]() { return bounds.removeFromTop (28); };

    auto r = row();
    instrumentNameLabel.setBounds (r.removeFromLeft (120));
    instrumentNameEditor.setBounds (r);

    bounds.removeFromTop (4);
    r = row();
    vendorNameLabel.setBounds (r.removeFromLeft (120));
    vendorNameEditor.setBounds (r);

    bounds.removeFromTop (4);
    r = row();
    categoryLabel.setBounds (r.removeFromLeft (120));
    categoryCombo.setBounds (r.removeFromLeft (150));

    bounds.removeFromTop (4);
    r = row();
    outputDirLabel.setBounds (r.removeFromLeft (120));
    outputDirButton.setBounds (r.removeFromLeft (80));
    outputDirPathLabel.setBounds (r);

    bounds.removeFromTop (4);
    installToSystemToggle.setBounds (row());

    bounds.removeFromTop (8);
    buildButton.setBounds (bounds.removeFromTop (35).reduced (40, 0));

    bounds.removeFromTop (4);
    progressBar.setBounds (bounds.removeFromTop (20));
}

void ExportPanel::chooseOutputDir()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Choose output directory");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this] (const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (result.isDirectory())
            {
                outputDir = result;
                outputDirPathLabel.setText (result.getFullPathName(), juce::dontSendNotification);
            }
        });
}

void ExportPanel::startBuild()
{
    if (outputDir == juce::File() || ! outputDir.isDirectory())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
            "Error", "Please select an output directory.");
        return;
    }

    if (instrumentNameEditor.getText().trim().isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
            "Error", "Please enter an instrument name.");
        return;
    }

    VST3Builder::BuildConfig config;
    config.instrumentName = instrumentNameEditor.getText().trim();
    config.vendorName = vendorNameEditor.getText().trim();

    auto catId = categoryCombo.getSelectedId();
    juce::StringArray categories = { "", "Instrument", "Synth", "Instrument|Sampler", "Instrument|Drum", "Other" };
    config.category = categories[catId];

    config.outputDir = outputDir;
    config.installToSystem = installToSystemToggle.getToggleState();

    // The slicer creates: samplesDir/samples/*.wav and samplesDir/mapping.json
    if (samplesDir.isDirectory())
    {
        auto subDir = samplesDir.getChildFile ("samples");
        auto searchDir = subDir.isDirectory() ? subDir : samplesDir;

        for (const auto& entry : juce::RangedDirectoryIterator (searchDir, false, "*.wav"))
            config.sampleFiles.add (entry.getFile());

        // Pass the mapping file if it exists
        auto slicerMapping = samplesDir.getChildFile ("mapping.json");
        if (slicerMapping.existsAsFile())
            config.mappingFile = slicerMapping;
    }

    if (skinEditorRef != nullptr)
    {
        auto skin = skinEditorRef->getSkinConfig();
        config.backgroundImage = skin.backgroundImage;
        config.logoImage = skin.logoImage;
        config.knobImage = skin.knobImage;
        config.knobColour = skin.knobColour;
        config.sliderColour = skin.sliderColour;
        config.textColour = skin.textColour;
        // Derive panel/header/accent from the chosen colours
        config.backgroundColour = juce::Colour (0xff1e1e2e);
        config.headerColour     = juce::Colour (0xff181825);
        config.panelColour      = juce::Colour (0xff313244);
        config.accentColour     = skin.knobColour.brighter (0.3f);
    }

    progressBar.setVisible (true);
    progress = 0.5;
    buildButton.setEnabled (false);

    juce::Thread::launch ([this, config]()
    {
        VST3Builder builder;
        auto result = builder.build (config);

        juce::MessageManager::callAsync ([this, result]()
        {
            progress = -1.0;
            progressBar.setVisible (false);
            buildButton.setEnabled (true);

            if (result.success)
            {
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                    "Success", "VST3 built successfully!\n" + result.outputPath.getFullPathName());
            }
            else
            {
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                    "Build Failed", result.errorMessage);
            }

            if (onBuildComplete)
                onBuildComplete (result.success, result.success ? result.outputPath.getFullPathName() : result.errorMessage);
        });
    });
}

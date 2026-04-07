#include "SkinEditor.h"

SkinEditor::SkinEditor()
{
    nameEditor.setText ("StemForge Instrument");
    addAndMakeVisible (nameLabel);
    addAndMakeVisible (nameEditor);

    addAndMakeVisible (bgLabel);
    addAndMakeVisible (bgButton);
    addAndMakeVisible (bgPathLabel);
    bgButton.onClick = [this] { chooseBackgroundImage(); };

    addAndMakeVisible (logoLabel);
    addAndMakeVisible (logoButton);
    addAndMakeVisible (logoPathLabel);
    logoButton.onClick = [this] { chooseLogoImage(); };

    addAndMakeVisible (knobColourLabel);
    addAndMakeVisible (knobColourButton);
    knobColourButton.onClick = [this] { pickColour (knobColour, knobColourButton); };

    addAndMakeVisible (sliderColourLabel);
    addAndMakeVisible (sliderColourButton);
    sliderColourButton.onClick = [this] { pickColour (sliderColour, sliderColourButton); };

    addAndMakeVisible (textColourLabel);
    addAndMakeVisible (textColourButton);
    textColourButton.onClick = [this] { pickColour (textColour, textColourButton); };

    setSize (400, 400);
}

SkinEditor::~SkinEditor() = default;

void SkinEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e2e));

    // Preview area
    auto previewArea = getLocalBounds().removeFromBottom (150).reduced (10);
    g.setColour (juce::Colour (0xff313244));
    g.fillRoundedRectangle (previewArea.toFloat(), 6.0f);

    if (previewBg.isValid())
        g.drawImage (previewBg, previewArea.toFloat(), juce::RectanglePlacement::stretchToFit);

    // Draw mock knobs with current colours
    auto knobArea = previewArea.reduced (20);
    int knobSize = 40;
    for (int i = 0; i < 4; ++i)
    {
        auto kb = knobArea.removeFromLeft (knobSize + 10).removeFromTop (knobSize);
        g.setColour (knobColour);
        g.drawEllipse (kb.toFloat(), 3.0f);
        g.setColour (sliderColour);
        g.fillEllipse (kb.reduced (8).toFloat());
    }

    g.setColour (textColour);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (nameEditor.getText(), previewArea.removeFromBottom (30), juce::Justification::centred);

    if (previewLogo.isValid())
    {
        auto logoArea = previewArea.removeFromRight (60).reduced (5);
        g.drawImage (previewLogo, logoArea.toFloat(), juce::RectanglePlacement::centred);
    }
}

void SkinEditor::resized()
{
    auto bounds = getLocalBounds().reduced (10);
    auto row = [&]() { return bounds.removeFromTop (30); };

    auto r = row();
    nameLabel.setBounds (r.removeFromLeft (120));
    nameEditor.setBounds (r);

    bounds.removeFromTop (5);
    r = row();
    bgLabel.setBounds (r.removeFromLeft (120));
    bgButton.setBounds (r.removeFromLeft (80));
    bgPathLabel.setBounds (r);

    bounds.removeFromTop (5);
    r = row();
    logoLabel.setBounds (r.removeFromLeft (120));
    logoButton.setBounds (r.removeFromLeft (80));
    logoPathLabel.setBounds (r);

    bounds.removeFromTop (5);
    r = row();
    knobColourLabel.setBounds (r.removeFromLeft (120));
    knobColourButton.setBounds (r.removeFromLeft (80));

    bounds.removeFromTop (5);
    r = row();
    sliderColourLabel.setBounds (r.removeFromLeft (120));
    sliderColourButton.setBounds (r.removeFromLeft (80));

    bounds.removeFromTop (5);
    r = row();
    textColourLabel.setBounds (r.removeFromLeft (120));
    textColourButton.setBounds (r.removeFromLeft (80));
}

SkinConfig SkinEditor::getSkinConfig() const
{
    SkinConfig config;
    config.instrumentName = nameEditor.getText();
    config.backgroundImage = backgroundFile;
    config.logoImage = logoFile;
    config.knobColour = knobColour;
    config.sliderColour = sliderColour;
    config.textColour = textColour;
    return config;
}

void SkinEditor::chooseBackgroundImage()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Choose background image",
        juce::File(), "*.png;*.jpg;*.jpeg");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (result.existsAsFile())
            {
                backgroundFile = result;
                bgPathLabel.setText (result.getFileName(), juce::dontSendNotification);
                previewBg = juce::ImageFileFormat::loadFrom (result);
                repaint();
            }
        });
}

void SkinEditor::chooseLogoImage()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Choose logo image",
        juce::File(), "*.png;*.jpg;*.jpeg");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (result.existsAsFile())
            {
                logoFile = result;
                logoPathLabel.setText (result.getFileName(), juce::dontSendNotification);
                previewLogo = juce::ImageFileFormat::loadFrom (result);
                repaint();
            }
        });
}

void SkinEditor::pickColour (juce::Colour& target, juce::TextButton& button)
{
    colourSelector = std::make_unique<juce::ColourSelector> (
        juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders | juce::ColourSelector::showColourspace);
    colourSelector->setCurrentColour (target);
    colourSelector->setSize (300, 400);
    colourSelector->addChangeListener (this);

    juce::CallOutBox::launchAsynchronously (std::move (colourSelector), button.getScreenBounds(), nullptr);
}

void SkinEditor::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (auto* cs = dynamic_cast<juce::ColourSelector*> (source))
    {
        // Update whichever colour was last picked
        repaint();
    }
}

void SkinEditor::updatePreview()
{
    repaint();
}

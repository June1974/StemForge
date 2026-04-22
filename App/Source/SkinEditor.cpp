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

    addAndMakeVisible (knobImageLabel);
    addAndMakeVisible (knobImageButton);
    addAndMakeVisible (knobImagePathLabel);
    knobImageButton.onClick = [this] { chooseKnobImage(); };

    addAndMakeVisible (knobColourLabel);
    addAndMakeVisible (knobColourButton);
    updateButtonColour (knobColourButton, knobColour);
    knobColourButton.onClick = [this] { pickColour (knobColour, knobColourButton); };

    addAndMakeVisible (sliderColourLabel);
    addAndMakeVisible (sliderColourButton);
    updateButtonColour (sliderColourButton, sliderColour);
    sliderColourButton.onClick = [this] { pickColour (sliderColour, sliderColourButton); };

    addAndMakeVisible (textColourLabel);
    addAndMakeVisible (textColourButton);
    updateButtonColour (textColourButton, textColour);
    textColourButton.onClick = [this] { pickColour (textColour, textColourButton); };

    setSize (400, 400);
}

SkinEditor::~SkinEditor() = default;

void SkinEditor::updateButtonColour (juce::TextButton& button, juce::Colour colour)
{
    button.setColour (juce::TextButton::buttonColourId, colour);
    // Use contrasting text colour
    button.setColour (juce::TextButton::textColourOffId,
                      colour.getPerceivedBrightness() > 0.5f ? juce::Colours::black : juce::Colours::white);
}

void SkinEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e2e));

    // Preview area
    auto previewArea = getLocalBounds().removeFromBottom (150).reduced (10);
    g.setColour (juce::Colour (0xff313244));
    g.fillRoundedRectangle (previewArea.toFloat(), 6.0f);

    if (previewBg.isValid())
        g.drawImage (previewBg, previewArea.toFloat(), juce::RectanglePlacement::stretchToFit);

    // Draw mock knobs - use image if available, otherwise coloured circles
    auto knobArea = previewArea.reduced (20);
    int knobSize = 40;
    for (int i = 0; i < 4; ++i)
    {
        auto kb = knobArea.removeFromLeft (knobSize + 10).removeFromTop (knobSize);
        if (previewKnob.isValid())
        {
            g.drawImage (previewKnob, kb.toFloat(), juce::RectanglePlacement::centred);
        }
        else
        {
            g.setColour (knobColour);
            g.drawEllipse (kb.toFloat(), 3.0f);
            g.setColour (sliderColour);
            g.fillEllipse (kb.reduced (8).toFloat());
        }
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
    knobImageLabel.setBounds (r.removeFromLeft (120));
    knobImageButton.setBounds (r.removeFromLeft (80));
    knobImagePathLabel.setBounds (r);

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
    config.knobImage = knobFile;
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

void SkinEditor::chooseKnobImage()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Choose knob image (PNG filmstrip or single knob)",
        juce::File(), "*.png;*.jpg;*.jpeg");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (result.existsAsFile())
            {
                knobFile = result;
                knobImagePathLabel.setText (result.getFileName(), juce::dontSendNotification);
                previewKnob = juce::ImageFileFormat::loadFrom (result);
                repaint();
            }
        });
}

void SkinEditor::pickColour (juce::Colour& target, juce::TextButton& button)
{
    // Remember which colour we're editing
    activeColourTarget = &target;
    activeColourButton = &button;

    auto selector = std::make_unique<juce::ColourSelector> (
        juce::ColourSelector::showColourAtTop
        | juce::ColourSelector::showSliders
        | juce::ColourSelector::showColourspace);

    selector->setCurrentColour (target);
    selector->setSize (300, 400);
    selector->addChangeListener (this);

    // The CallOutBox takes ownership but we can still listen to changes
    juce::CallOutBox::launchAsynchronously (std::move (selector), button.getScreenBounds(), nullptr);
}

void SkinEditor::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (auto* cs = dynamic_cast<juce::ColourSelector*> (source))
    {
        auto newColour = cs->getCurrentColour();

        if (activeColourTarget != nullptr)
            *activeColourTarget = newColour;

        if (activeColourButton != nullptr)
            updateButtonColour (*activeColourButton, newColour);

        repaint();
    }
}

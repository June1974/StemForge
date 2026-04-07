#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

struct SkinConfig
{
    juce::String instrumentName = "StemForge Instrument";
    juce::File backgroundImage;
    juce::File logoImage;
    juce::Colour knobColour   { 0xff89b4fa };
    juce::Colour sliderColour { 0xffa6e3a1 };
    juce::Colour textColour   { 0xffcdd6f4 };
};

class SkinEditor : public juce::Component,
                   private juce::ChangeListener
{
public:
    SkinEditor();
    ~SkinEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    SkinConfig getSkinConfig() const;

private:
    juce::Label nameLabel { {}, "Instrument Name:" };
    juce::TextEditor nameEditor;

    juce::Label bgLabel { {}, "Background:" };
    juce::TextButton bgButton { "Choose..." };
    juce::Label bgPathLabel;

    juce::Label logoLabel { {}, "Logo:" };
    juce::TextButton logoButton { "Choose..." };
    juce::Label logoPathLabel;

    juce::Label knobColourLabel { {}, "Knob Colour:" };
    juce::TextButton knobColourButton { "Pick" };

    juce::Label sliderColourLabel { {}, "Slider Colour:" };
    juce::TextButton sliderColourButton { "Pick" };

    juce::Label textColourLabel { {}, "Text Colour:" };
    juce::TextButton textColourButton { "Pick" };

    // Preview
    juce::Image previewBg;
    juce::Image previewLogo;

    juce::File backgroundFile;
    juce::File logoFile;
    juce::Colour knobColour   { 0xff89b4fa };
    juce::Colour sliderColour { 0xffa6e3a1 };
    juce::Colour textColour   { 0xffcdd6f4 };

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::ColourSelector> colourSelector;

    void chooseBackgroundImage();
    void chooseLogoImage();
    void pickColour (juce::Colour& target, juce::TextButton& button);
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void updatePreview();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SkinEditor)
};

#pragma once

#include <juce_graphics/juce_graphics.h>
#include <juce_core/juce_core.h>

class SkinLoader
{
public:
    SkinLoader();

    bool loadFromJson (const juce::File& jsonFile);

    juce::String getInstrumentName() const     { return instrumentName; }
    juce::String getFontName() const           { return fontName; }

    juce::Colour getBackgroundColour() const   { return backgroundColour; }
    juce::Colour getKnobColour() const         { return knobColour; }
    juce::Colour getSliderColour() const       { return sliderColour; }
    juce::Colour getTextColour() const         { return textColour; }
    juce::Colour getAccentColour() const       { return accentColour; }
    juce::Colour getHeaderColour() const       { return headerColour; }
    juce::Colour getPanelColour() const        { return panelColour; }

    juce::Image getBackgroundImage() const     { return backgroundImage; }
    juce::Image getLogoImage() const           { return logoImage; }
    juce::Image getKnobImage() const           { return knobImage; }

    bool hasBackgroundImage() const            { return backgroundImage.isValid(); }
    bool hasLogoImage() const                  { return logoImage.isValid(); }
    bool hasKnobImage() const                  { return knobImage.isValid(); }

    juce::File getResourcesDir() const         { return resourcesDir; }

private:
    juce::String instrumentName = "StemForge Sampler";
    juce::String fontName       = "Arial";

    juce::Colour backgroundColour { 0xff1e1e2e };
    juce::Colour knobColour       { 0xff89b4fa };
    juce::Colour sliderColour     { 0xffa6e3a1 };
    juce::Colour textColour       { 0xffcdd6f4 };
    juce::Colour accentColour     { 0xfff38ba8 };
    juce::Colour headerColour     { 0xff181825 };
    juce::Colour panelColour      { 0xff313244 };

    juce::Image backgroundImage;
    juce::Image logoImage;
    juce::Image knobImage;

    juce::File resourcesDir;

    static juce::Colour parseColour (const juce::String& colourString, juce::Colour fallback);
    juce::Image loadImage (const juce::String& filename);
};

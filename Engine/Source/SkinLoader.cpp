#include "SkinLoader.h"
#include <juce_graphics/juce_graphics.h>

SkinLoader::SkinLoader() {}

bool SkinLoader::loadFromJson (const juce::File& jsonFile)
{
    if (! jsonFile.existsAsFile())
        return false;

    resourcesDir = jsonFile.getParentDirectory();

    auto jsonText = jsonFile.loadFileAsString();
    auto parsed = juce::JSON::parse (jsonText);

    if (! parsed.isObject())
        return false;

    auto* obj = parsed.getDynamicObject();
    if (obj == nullptr)
        return false;

    instrumentName = obj->getProperty ("name").toString();
    if (instrumentName.isEmpty())
        instrumentName = "StemForge Sampler";

    if (obj->hasProperty ("skin"))
    {
        auto skin = obj->getProperty ("skin");
        if (auto* skinObj = skin.getDynamicObject())
        {
            if (skinObj->hasProperty ("font"))
                fontName = skinObj->getProperty ("font").toString();

            if (skinObj->hasProperty ("background_color"))
                backgroundColour = parseColour (skinObj->getProperty ("background_color").toString(), backgroundColour);

            if (skinObj->hasProperty ("knob_color"))
                knobColour = parseColour (skinObj->getProperty ("knob_color").toString(), knobColour);

            if (skinObj->hasProperty ("slider_color"))
                sliderColour = parseColour (skinObj->getProperty ("slider_color").toString(), sliderColour);

            if (skinObj->hasProperty ("text_color"))
                textColour = parseColour (skinObj->getProperty ("text_color").toString(), textColour);

            if (skinObj->hasProperty ("accent_color"))
                accentColour = parseColour (skinObj->getProperty ("accent_color").toString(), accentColour);

            if (skinObj->hasProperty ("header_color"))
                headerColour = parseColour (skinObj->getProperty ("header_color").toString(), headerColour);

            if (skinObj->hasProperty ("panel_color"))
                panelColour = parseColour (skinObj->getProperty ("panel_color").toString(), panelColour);

            if (skinObj->hasProperty ("background_image"))
                backgroundImage = loadImage (skinObj->getProperty ("background_image").toString());

            if (skinObj->hasProperty ("logo_image"))
                logoImage = loadImage (skinObj->getProperty ("logo_image").toString());

            if (skinObj->hasProperty ("knob_image"))
                knobImage = loadImage (skinObj->getProperty ("knob_image").toString());
        }
    }

    return true;
}

juce::Colour SkinLoader::parseColour (const juce::String& colourString, juce::Colour fallback)
{
    if (colourString.isEmpty())
        return fallback;

    juce::String hex = colourString.trimCharactersAtStart ("#");

    if (hex.length() == 6)
        hex = "ff" + hex;

    return juce::Colour (static_cast<juce::uint32> (hex.getHexValue64()));
}

juce::Image SkinLoader::loadImage (const juce::String& filename)
{
    if (filename.isEmpty())
        return {};

    auto file = resourcesDir.getChildFile (filename);
    if (! file.existsAsFile())
        return {};

    return juce::ImageFileFormat::loadFrom (file);
}

#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>

class VST3Builder
{
public:
    struct BuildConfig
    {
        juce::String instrumentName = "StemForge Instrument";
        juce::String vendorName     = "StemForge";
        juce::String category       = "Instrument|Sampler";
        juce::File outputDir;
        bool installToSystem        = false;

        juce::Array<juce::File> sampleFiles;
        juce::File mappingFile;  // Pre-generated mapping.json from slicer

        // Skin
        juce::File backgroundImage;
        juce::File logoImage;
        juce::File knobImage;
        juce::Colour backgroundColour = juce::Colour (0xff1e1e2e);
        juce::Colour knobColour       = juce::Colour (0xFF00D4AA);
        juce::Colour sliderColour     = juce::Colour (0xFF0088FF);
        juce::Colour textColour       = juce::Colours::white;
        juce::Colour accentColour     = juce::Colour (0xfff38ba8);
        juce::Colour headerColour     = juce::Colour (0xff181825);
        juce::Colour panelColour      = juce::Colour (0xff313244);
    };

    struct BuildResult
    {
        bool success = false;
        juce::String errorMessage;
        juce::File outputPath;
    };

    VST3Builder() = default;

    BuildResult build (const BuildConfig& config);

private:
    bool createFolderStructure (const juce::File& bundleRoot);
    bool copySamplerDll (const juce::File& bundleRoot);
    bool copySamples (const BuildConfig& config, const juce::File& resourcesDir);
    bool copySkinFiles (const BuildConfig& config, const juce::File& resourcesDir);
    bool generateMappingJson (const BuildConfig& config, const juce::File& resourcesDir);
    bool generateInstrumentJson (const BuildConfig& config, const juce::File& resourcesDir);
    bool generateModuleInfoJson (const BuildConfig& config, const juce::File& bundleRoot);
    bool installToSystemFolder (const juce::File& bundleRoot);

    juce::String generateUUID() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VST3Builder)
};

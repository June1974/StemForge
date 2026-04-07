#include "VST3Builder.h"

VST3Builder::BuildResult VST3Builder::build (const BuildConfig& config)
{
    BuildResult result;

    auto safeName = config.instrumentName.removeCharacters ("\\/:*?\"<>|");
    if (safeName.isEmpty())
    {
        result.errorMessage = "Invalid instrument name.";
        return result;
    }

    auto bundleRoot = config.outputDir.getChildFile (safeName + ".vst3");
    result.outputPath = bundleRoot;

    if (! createFolderStructure (bundleRoot))
    {
        result.errorMessage = "Failed to create folder structure.";
        return result;
    }

    auto resourcesDir = bundleRoot.getChildFile ("Contents").getChildFile ("Resources");

    if (! copySamplerDll (bundleRoot))
    {
        result.errorMessage = "Failed to copy sampler DLL. Ensure the Engine has been compiled first.";
        return result;
    }

    if (! copySamples (config, resourcesDir))
    {
        result.errorMessage = "Failed to copy sample files.";
        return result;
    }

    if (! copySkinFiles (config, resourcesDir))
    {
        result.errorMessage = "Failed to copy skin files.";
        return result;
    }

    if (! generateInstrumentJson (config, resourcesDir))
    {
        result.errorMessage = "Failed to generate instrument.json.";
        return result;
    }

    if (! generateMappingJson (config, resourcesDir))
    {
        result.errorMessage = "Failed to generate mapping.json.";
        return result;
    }

    if (! generateModuleInfoJson (config, bundleRoot))
    {
        result.errorMessage = "Failed to generate moduleinfo.json.";
        return result;
    }

    if (config.installToSystem)
    {
        if (! installToSystemFolder (bundleRoot))
        {
            result.errorMessage = "VST3 built but failed to install to system folder (may need admin rights).";
            result.success = true; // Still a partial success
            return result;
        }
    }

    result.success = true;
    return result;
}

bool VST3Builder::createFolderStructure (const juce::File& bundleRoot)
{
    auto contentsDir = bundleRoot.getChildFile ("Contents");
    auto archDir = contentsDir.getChildFile ("x86_64-win");
    auto resourcesDir = contentsDir.getChildFile ("Resources");
    auto samplesDir = resourcesDir.getChildFile ("samples");
    auto skinDir = resourcesDir.getChildFile ("skin");

    return archDir.createDirectory().wasOk()
        && samplesDir.createDirectory().wasOk()
        && skinDir.createDirectory().wasOk();
}

bool VST3Builder::copySamplerDll (const juce::File& bundleRoot)
{
    // Look for the compiled StemForgeSampler VST3 DLL in known locations
    auto appDir = juce::File::getSpecialLocation (juce::File::currentApplicationFile).getParentDirectory();
    auto searchPaths = juce::Array<juce::File> {
        appDir.getChildFile ("StemForgeSampler.vst3"),
        appDir.getParentDirectory().getChildFile ("Engine").getChildFile ("StemForgeSampler_artefacts")
            .getChildFile ("Release").getChildFile ("VST3").getChildFile ("StemForge Sampler.vst3")
            .getChildFile ("Contents").getChildFile ("x86_64-win").getChildFile ("StemForge Sampler.vst3"),
        appDir.getParentDirectory().getChildFile ("build").getChildFile ("Engine")
            .getChildFile ("StemForgeSampler_artefacts").getChildFile ("Release").getChildFile ("VST3")
            .getChildFile ("StemForge Sampler.vst3").getChildFile ("Contents")
            .getChildFile ("x86_64-win").getChildFile ("StemForge Sampler.vst3")
    };

    auto destDir = bundleRoot.getChildFile ("Contents").getChildFile ("x86_64-win");

    for (auto& candidate : searchPaths)
    {
        if (candidate.existsAsFile())
            return candidate.copyFileTo (destDir.getChildFile ("StemForge Sampler.vst3"));
    }

    // If no pre-compiled DLL found, create a placeholder readme
    destDir.getChildFile ("README.txt").replaceWithText (
        "Place the compiled StemForge Sampler.vst3 DLL in this directory.\n"
        "Build the Engine project first with CMake.\n");
    return true;
}

bool VST3Builder::copySamples (const BuildConfig& config, const juce::File& resourcesDir)
{
    auto samplesDir = resourcesDir.getChildFile ("samples");

    for (auto& sampleFile : config.sampleFiles)
    {
        if (sampleFile.existsAsFile())
        {
            if (! sampleFile.copyFileTo (samplesDir.getChildFile (sampleFile.getFileName())))
                return false;
        }
    }
    return true;
}

bool VST3Builder::copySkinFiles (const BuildConfig& config, const juce::File& resourcesDir)
{
    auto skinDir = resourcesDir.getChildFile ("skin");

    if (config.backgroundImage.existsAsFile())
        config.backgroundImage.copyFileTo (skinDir.getChildFile ("background" + config.backgroundImage.getFileExtension()));

    if (config.logoImage.existsAsFile())
        config.logoImage.copyFileTo (skinDir.getChildFile ("logo" + config.logoImage.getFileExtension()));

    return true;
}

bool VST3Builder::generateMappingJson (const BuildConfig& config, const juce::File& resourcesDir)
{
    // Check if a mapping.json already exists in the samples directory
    // If so, copy it. Otherwise, generate a basic one from the sample files.
    auto existingMapping = config.outputDir.getChildFile ("mapping.json");
    if (existingMapping.existsAsFile())
        return existingMapping.copyFileTo (resourcesDir.getChildFile ("mapping.json"));

    // Generate basic mapping from sample filenames
    auto samplesArray = juce::Array<juce::var>();
    int noteIndex = 36; // Start at C2

    for (auto& sampleFile : config.sampleFiles)
    {
        auto* sampleObj = new juce::DynamicObject();
        sampleObj->setProperty ("file", "samples/" + sampleFile.getFileName());
        sampleObj->setProperty ("root_note", noteIndex);
        sampleObj->setProperty ("lo_note", juce::jmax (0, noteIndex - 2));
        sampleObj->setProperty ("hi_note", juce::jmin (127, noteIndex + 2));
        sampleObj->setProperty ("lo_vel", 1);
        sampleObj->setProperty ("hi_vel", 127);
        sampleObj->setProperty ("loop_start", -1);
        sampleObj->setProperty ("loop_end", -1);
        sampleObj->setProperty ("loop_mode", "none");
        samplesArray.add (juce::var (sampleObj));
        noteIndex++;
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("instrument", config.instrumentName);
    root->setProperty ("sample_rate", 44100);
    root->setProperty ("samples", samplesArray);

    auto json = juce::JSON::toString (juce::var (root));
    return resourcesDir.getChildFile ("mapping.json").replaceWithText (json);
}

bool VST3Builder::generateInstrumentJson (const BuildConfig& config, const juce::File& resourcesDir)
{
    auto* skin = new juce::DynamicObject();

    auto bgExt = config.backgroundImage.existsAsFile() ? config.backgroundImage.getFileExtension() : ".png";
    auto logoExt = config.logoImage.existsAsFile() ? config.logoImage.getFileExtension() : ".png";

    skin->setProperty ("background", config.backgroundImage.existsAsFile() ? "skin/background" + bgExt : "");
    skin->setProperty ("knob_color", config.knobColour.toDisplayString (true));
    skin->setProperty ("slider_color", config.sliderColour.toDisplayString (true));
    skin->setProperty ("text_color", config.textColour.toDisplayString (true));
    skin->setProperty ("logo", config.logoImage.existsAsFile() ? "skin/logo" + logoExt : "");
    skin->setProperty ("font", "Inter");

    auto* root = new juce::DynamicObject();
    root->setProperty ("name", config.instrumentName);
    root->setProperty ("vendor", config.vendorName);
    root->setProperty ("category", config.category);
    root->setProperty ("uid", generateUUID());
    root->setProperty ("version", "1.0.0");
    root->setProperty ("skin", juce::var (skin));

    auto json = juce::JSON::toString (juce::var (root));
    return resourcesDir.getChildFile ("instrument.json").replaceWithText (json);
}

bool VST3Builder::generateModuleInfoJson (const BuildConfig& config, const juce::File& bundleRoot)
{
    auto uid = generateUUID();

    auto* classInfo = new juce::DynamicObject();
    classInfo->setProperty ("cid", uid);
    classInfo->setProperty ("category", "Audio Module Class");
    classInfo->setProperty ("name", config.instrumentName);
    classInfo->setProperty ("vendor", config.vendorName);
    classInfo->setProperty ("version", "1.0.0");
    classInfo->setProperty ("sdkVersion", "VST 3.7.0");

    auto* subCat = new juce::DynamicObject();
    subCat->setProperty ("sub_categories", juce::StringArray::fromTokens (config.category, "|", ""));

    auto classesArray = juce::Array<juce::var>();
    classesArray.add (juce::var (classInfo));

    auto* root = new juce::DynamicObject();
    root->setProperty ("Name", config.instrumentName);
    root->setProperty ("Version", "1.0.0");
    root->setProperty ("Factory Info", juce::var (new juce::DynamicObject()));
    root->setProperty ("Classes", classesArray);

    auto json = juce::JSON::toString (juce::var (root));
    return bundleRoot.getChildFile ("Contents").getChildFile ("moduleinfo.json").replaceWithText (json);
}

bool VST3Builder::installToSystemFolder (const juce::File& bundleRoot)
{
    auto systemVst3 = juce::File ("C:\\Program Files\\Common Files\\VST3");
    if (! systemVst3.isDirectory())
        systemVst3.createDirectory();

    auto dest = systemVst3.getChildFile (bundleRoot.getFileName());
    if (dest.exists())
        dest.deleteRecursively();

    return bundleRoot.copyDirectoryTo (dest);
}

juce::String VST3Builder::generateUUID() const
{
    return juce::Uuid().toString();
}

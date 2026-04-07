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
    // The exe is at: build/App/StemForgeApp_artefacts/Release/StemForge.exe
    // The DLL is at: build/Engine/StemForgeSampler_artefacts/Release/VST3/StemForge Sampler.vst3/Contents/x86_64-win/StemForge Sampler.vst3
    auto appDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    // Go up to build root: Release -> StemForgeApp_artefacts -> App -> build
    auto buildRoot = appDir.getParentDirectory().getParentDirectory().getParentDirectory();

    auto dllPath = buildRoot.getChildFile ("Engine")
        .getChildFile ("StemForgeSampler_artefacts")
        .getChildFile ("Release").getChildFile ("VST3")
        .getChildFile ("StemForge Sampler.vst3")
        .getChildFile ("Contents").getChildFile ("x86_64-win")
        .getChildFile ("StemForge Sampler.vst3");

    auto destDir = bundleRoot.getChildFile ("Contents").getChildFile ("x86_64-win");
    auto destFile = destDir.getChildFile (bundleRoot.getFileNameWithoutExtension() + ".vst3");

    juce::Logger::writeToLog ("VST3Builder: Looking for DLL at: " + dllPath.getFullPathName());
    juce::Logger::writeToLog ("VST3Builder: DLL exists: " + juce::String (dllPath.existsAsFile() ? "YES" : "NO"));
    juce::Logger::writeToLog ("VST3Builder: Copying to: " + destFile.getFullPathName());

    if (dllPath.existsAsFile())
        return dllPath.copyFileTo (destFile);

    // Also try next to the exe
    auto localDll = appDir.getChildFile ("StemForge Sampler.vst3");
    if (localDll.existsAsFile())
        return localDll.copyFileTo (destFile);

    juce::Logger::writeToLog ("VST3Builder: ERROR - DLL not found!");
    return false;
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

    if (config.knobImage.existsAsFile())
        config.knobImage.copyFileTo (skinDir.getChildFile ("knob" + config.knobImage.getFileExtension()));

    return true;
}

bool VST3Builder::generateMappingJson (const BuildConfig& config, const juce::File& resourcesDir)
{
    // Use the pre-generated mapping from the slicer if available
    if (config.mappingFile.existsAsFile())
        return config.mappingFile.copyFileTo (resourcesDir.getChildFile ("mapping.json"));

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

    // Keys must match what SkinLoader reads
    skin->setProperty ("background_image", config.backgroundImage.existsAsFile() ? "skin/background" + bgExt : "");
    skin->setProperty ("logo_image", config.logoImage.existsAsFile() ? "skin/logo" + logoExt : "");
    skin->setProperty ("knob_image", config.knobImage.existsAsFile() ? "skin/knob" + config.knobImage.getFileExtension() : "");
    skin->setProperty ("background_color", "#" + config.backgroundColour.toDisplayString (false));
    skin->setProperty ("knob_color", "#" + config.knobColour.toDisplayString (false));
    skin->setProperty ("slider_color", "#" + config.sliderColour.toDisplayString (false));
    skin->setProperty ("text_color", "#" + config.textColour.toDisplayString (false));
    skin->setProperty ("accent_color", "#" + config.accentColour.toDisplayString (false));
    skin->setProperty ("header_color", "#" + config.headerColour.toDisplayString (false));
    skin->setProperty ("panel_color", "#" + config.panelColour.toDisplayString (false));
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

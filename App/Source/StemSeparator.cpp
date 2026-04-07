#include "StemSeparator.h"

StemSeparator::StemSeparator() = default;

StemSeparator::~StemSeparator()
{
    cancel();
}

void StemSeparator::separate (const juce::File& inputFile,
                              const juce::File& outputDir,
                              ProgressCallback progressCb,
                              CompletionCallback completionCb)
{
    cancel();

    thread = std::make_unique<SeparationThread> (inputFile, outputDir,
                                                  std::move (progressCb),
                                                  std::move (completionCb));
    thread->startThread();
}

void StemSeparator::cancel()
{
    if (thread != nullptr)
    {
        thread->signalThreadShouldExit();
        thread->waitForThreadToExit (10000);
        thread.reset();
    }
}

bool StemSeparator::isRunning() const
{
    return thread != nullptr && thread->isThreadRunning();
}

//==============================================================================
StemSeparator::SeparationThread::SeparationThread (const juce::File& input,
                                                    const juce::File& output,
                                                    ProgressCallback progress,
                                                    CompletionCallback completion)
    : juce::Thread ("StemSeparation"),
      inputFile (input),
      outputDir (output),
      progressCallback (std::move (progress)),
      completionCallback (std::move (completion))
{
}

static void writeDebugLog (const juce::String& msg)
{
    // Write debug log to a file next to the exe so user can check
    auto logFile = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                       .getSiblingFile ("StemForge_debug.log");
    logFile.appendText (juce::Time::getCurrentTime().toString (true, true, true, true) + "  " + msg + "\n");
}

void StemSeparator::SeparationThread::run()
{
    // Build command: python separate.py --input <wav> --output <dir>
    auto appDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    // Navigate from build/App/StemForgeApp_artefacts/Release/ up to project root
    auto projectRoot = appDir.getParentDirectory().getParentDirectory().getParentDirectory().getParentDirectory();
    auto scriptFile = projectRoot.getChildFile ("Python").getChildFile ("separate.py");

    // Find Python executable - try several locations (avoid WindowsApps alias)
    juce::String pythonExe;
    juce::StringArray pythonPaths = {
        "C:\\Users\\Hp Zenbook\\AppData\\Local\\Python\\pythoncore-3.14-64\\python.exe",
        "C:\\Python314\\python.exe",
        "C:\\Python313\\python.exe",
        "C:\\Python312\\python.exe",
        "C:\\Program Files\\Python314\\python.exe",
        "C:\\Program Files\\Python313\\python.exe"
    };
    for (auto& p : pythonPaths)
    {
        if (juce::File (p).existsAsFile())
        {
            pythonExe = p;
            break;
        }
    }

    if (pythonExe.isEmpty())
        pythonExe = "python";  // fallback to PATH

    juce::String command = juce::String ("\"") + pythonExe + "\" \""
        + scriptFile.getFullPathName() + "\""
        + " --input \"" + inputFile.getFullPathName() + "\""
        + " --output \"" + outputDir.getFullPathName() + "\"";

    writeDebugLog ("=== SEPARATION START ===");
    writeDebugLog ("Python: " + pythonExe);
    writeDebugLog ("Script: " + scriptFile.getFullPathName() + " exists=" + juce::String (scriptFile.existsAsFile() ? "true" : "false"));
    writeDebugLog ("Input:  " + inputFile.getFullPathName() + " exists=" + juce::String (inputFile.existsAsFile() ? "true" : "false") + " size=" + juce::String (inputFile.getSize()));
    writeDebugLog ("Output: " + outputDir.getFullPathName());
    writeDebugLog ("Command: " + command);

    juce::ChildProcess process;
    bool started = process.start (command);

    if (! started)
    {
        writeDebugLog ("ERROR: ChildProcess.start() returned false!");

        StemPaths emptyPaths;
        emptyPaths.outputDir = outputDir;

        if (completionCallback)
            completionCallback (emptyPaths);

        return;
    }

    writeDebugLog ("Process started OK, reading output...");

    // Read output line by line, looking for progress and JSON result
    juce::String accumulatedOutput;
    juce::String lastJsonLine;

    while (! threadShouldExit())
    {
        // Read available output
        char buffer[4096];
        auto bytesRead = process.readProcessOutput (buffer, sizeof (buffer) - 1);

        if (bytesRead > 0)
        {
            buffer[bytesRead] = '\0';
            juce::String chunk (buffer, static_cast<size_t> (bytesRead));
            accumulatedOutput += chunk;

            // Parse lines for progress updates
            auto lines = juce::StringArray::fromLines (chunk);

            for (auto& line : lines)
            {
                line = line.trim();
                if (line.isEmpty())
                    continue;

                if (line.startsWith ("PROGRESS:"))
                {
                    float progress = line.fromFirstOccurrenceOf ("PROGRESS:", false, true)
                                         .trim().getFloatValue();
                    if (progressCallback)
                        progressCallback (juce::jlimit (0.0f, 1.0f, progress));
                }
                else if (line.startsWith ("{"))
                {
                    lastJsonLine = line;
                }
            }
        }

        if (! process.isRunning())
            break;

        Thread::sleep (100);
    }

    // Read any remaining output
    {
        char buffer[4096];
        auto bytesRead = process.readProcessOutput (buffer, sizeof (buffer) - 1);
        if (bytesRead > 0)
        {
            buffer[bytesRead] = '\0';
            juce::String chunk (buffer, static_cast<size_t> (bytesRead));
            accumulatedOutput += chunk;

            auto lines = juce::StringArray::fromLines (chunk);
            for (auto& line : lines)
            {
                line = line.trim();
                if (line.startsWith ("{"))
                    lastJsonLine = line;
            }
        }
    }

    writeDebugLog ("Process finished. Output length: " + juce::String (accumulatedOutput.length()));
    writeDebugLog ("Full output:\n" + accumulatedOutput);
    writeDebugLog ("Last JSON: " + lastJsonLine);

    // Parse the JSON output for stem paths
    StemPaths paths;
    paths.outputDir = outputDir;

    if (lastJsonLine.isNotEmpty())
    {
        paths = parseJsonOutput (lastJsonLine, outputDir);
    }
    else
    {
        // Fallback: look for standard Demucs output filenames
        paths.vocals = outputDir.getChildFile ("vocals.wav");
        paths.bass   = outputDir.getChildFile ("bass.wav");
        paths.drums  = outputDir.getChildFile ("drums.wav");
        paths.guitar = outputDir.getChildFile ("guitar.wav");
        paths.piano  = outputDir.getChildFile ("piano.wav");
        paths.other  = outputDir.getChildFile ("other.wav");
    }

    writeDebugLog ("Vocals: " + paths.vocals.getFullPathName() + " exists=" + juce::String (paths.vocals.existsAsFile() ? "true" : "false"));
    writeDebugLog ("Bass:   " + paths.bass.getFullPathName() + " exists=" + juce::String (paths.bass.existsAsFile() ? "true" : "false"));
    writeDebugLog ("Drums:  " + paths.drums.getFullPathName() + " exists=" + juce::String (paths.drums.existsAsFile() ? "true" : "false"));
    writeDebugLog ("Guitar: " + paths.guitar.getFullPathName() + " exists=" + juce::String (paths.guitar.existsAsFile() ? "true" : "false"));
    writeDebugLog ("Piano:  " + paths.piano.getFullPathName() + " exists=" + juce::String (paths.piano.existsAsFile() ? "true" : "false"));
    writeDebugLog ("Other:  " + paths.other.getFullPathName() + " exists=" + juce::String (paths.other.existsAsFile() ? "true" : "false"));
    writeDebugLog ("=== SEPARATION END ===\n");

    if (progressCallback)
        progressCallback (1.0f);

    if (completionCallback)
        completionCallback (paths);
}

StemSeparator::StemPaths StemSeparator::SeparationThread::parseJsonOutput (
    const juce::String& jsonStr, const juce::File& outDir)
{
    StemPaths paths;
    paths.outputDir = outDir;

    auto json = juce::JSON::parse (jsonStr);

    if (json.isObject())
    {
        // The Python script outputs: {"success": true, "stems": {"vocals": "path", ...}}
        auto stemsObj = json.getProperty ("stems", {});

        // If "stems" key exists, use it; otherwise try top-level keys
        auto source = stemsObj.isObject() ? stemsObj : json;

        auto getPath = [&] (const juce::String& key) -> juce::File
        {
            auto val = source.getProperty (key, {});
            if (val.isString())
            {
                juce::String pathStr = val.toString();
                if (juce::File::isAbsolutePath (pathStr))
                    return juce::File (pathStr);
                return outDir.getChildFile (pathStr);
            }
            return {};
        };

        paths.vocals = getPath ("vocals");
        paths.bass   = getPath ("bass");
        paths.drums  = getPath ("drums");
        paths.guitar = getPath ("guitar");
        paths.piano  = getPath ("piano");
        paths.other  = getPath ("other");
    }

    return paths;
}

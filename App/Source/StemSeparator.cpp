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

void StemSeparator::SeparationThread::run()
{
    // Build command: python separate.py --input <wav> --output <dir>
    auto appDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    // Navigate from build/App/StemForgeApp_artefacts/Release/ up to project root
    auto projectRoot = appDir.getParentDirectory().getParentDirectory().getParentDirectory().getParentDirectory();
    auto scriptFile = projectRoot.getChildFile ("Python").getChildFile ("separate.py");

    juce::String command = juce::String ("python \"") + scriptFile.getFullPathName() + "\""
        + " --input \"" + inputFile.getFullPathName() + "\""
        + " --output \"" + outputDir.getFullPathName() + "\"";

    juce::ChildProcess process;
    bool started = process.start (command);

    if (! started)
    {
        // Process failed to start -- return empty paths
        StemPaths emptyPaths;
        emptyPaths.outputDir = outputDir;

        if (completionCallback)
            completionCallback (emptyPaths);

        return;
    }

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

                // Check for progress: lines like "PROGRESS: 0.45"
                if (line.startsWith ("PROGRESS:"))
                {
                    float progress = line.fromFirstOccurrenceOf ("PROGRESS:", false, true)
                                         .trim().getFloatValue();
                    if (progressCallback)
                        progressCallback (juce::jlimit (0.0f, 1.0f, progress));
                }
                // Check for JSON output (starts with '{')
                else if (line.startsWith ("{"))
                {
                    lastJsonLine = line;
                }
            }
        }

        if (! process.isRunning())
            break;

        // Small sleep to avoid busy-waiting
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
        paths.other  = outputDir.getChildFile ("other.wav");
    }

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
        auto getPath = [&] (const juce::String& key) -> juce::File
        {
            auto val = json.getProperty (key, {});
            if (val.isString())
            {
                juce::String pathStr = val.toString();
                juce::File f (pathStr);
                if (juce::File::isAbsolutePath (pathStr))
                    return f;
                return outDir.getChildFile (pathStr);
            }
            return {};
        };

        paths.vocals = getPath ("vocals");
        paths.bass   = getPath ("bass");
        paths.drums  = getPath ("drums");
        paths.other  = getPath ("other");
    }

    return paths;
}

#include "NoteSlicerBridge.h"

NoteSlicerBridge::NoteSlicerBridge() = default;

NoteSlicerBridge::~NoteSlicerBridge()
{
    cancel();
}

void NoteSlicerBridge::slice (const juce::File& inputFile,
                              const juce::File& outputDir,
                              const juce::String& type,
                              CompletionCallback callback)
{
    cancel();

    thread = std::make_unique<SlicerThread> (inputFile, outputDir, type, std::move (callback));
    thread->startThread();
}

void NoteSlicerBridge::cancel()
{
    if (thread != nullptr)
    {
        thread->signalThreadShouldExit();
        thread->waitForThreadToExit (30000);
        thread.reset();
    }
}

bool NoteSlicerBridge::isRunning() const
{
    return thread != nullptr && thread->isThreadRunning();
}

static void writeSlicerLog (const juce::String& msg)
{
    auto logFile = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                       .getSiblingFile ("StemForge_slicer.log");
    logFile.appendText (juce::Time::getCurrentTime().toString (true, true, true, true) + "  " + msg + "\n");
}

//==============================================================================
NoteSlicerBridge::SlicerThread::SlicerThread (const juce::File& input,
                                              const juce::File& output,
                                              const juce::String& sliceType,
                                              CompletionCallback cb)
    : juce::Thread ("NoteSlicer"),
      inputFile (input),
      outputDir (output),
      type (sliceType),
      completionCallback (std::move (cb))
{
}

void NoteSlicerBridge::SlicerThread::run()
{
    auto appDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    auto projectRoot = appDir.getParentDirectory().getParentDirectory().getParentDirectory().getParentDirectory();
    auto scriptFile = projectRoot.getChildFile ("Python").getChildFile ("slice_notes.py");

    // Find Python executable (same logic as StemSeparator)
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
        pythonExe = "python";

    juce::String command = juce::String ("\"") + pythonExe + "\" \""
        + scriptFile.getFullPathName() + "\""
        + " --input \"" + inputFile.getFullPathName() + "\""
        + " --output \"" + outputDir.getFullPathName() + "\""
        + " --type " + type
        + " --silence_threshold -50";  // Lower threshold to catch more content

    writeSlicerLog ("=== SLICE START ===");
    writeSlicerLog ("Command: " + command);
    writeSlicerLog ("Script exists: " + juce::String (scriptFile.existsAsFile() ? "true" : "false"));
    writeSlicerLog ("Input exists: " + juce::String (inputFile.existsAsFile() ? "true" : "false"));

    juce::ChildProcess process;
    bool started = process.start (command);

    SliceResult result;
    result.outputDir = outputDir;

    if (! started)
    {
        writeSlicerLog ("ERROR: Failed to start process");
        result.errorMessage = "Failed to start Python slice_notes.py process.";
        if (completionCallback)
            completionCallback (result);
        return;
    }

    writeSlicerLog ("Process started OK");

    // Read all output
    juce::String accumulatedOutput;
    juce::String lastJsonLine;

    while (! threadShouldExit())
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
                if (line.startsWith ("{") || line.startsWith ("["))
                    lastJsonLine = line;
            }
        }

        if (! process.isRunning())
            break;

        Thread::sleep (100);
    }

    // Read remaining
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
                if (line.startsWith ("{") || line.startsWith ("["))
                    lastJsonLine = line;
            }
        }
    }

    writeSlicerLog ("Output:\n" + accumulatedOutput);
    writeSlicerLog ("JSON: " + lastJsonLine);

    if (lastJsonLine.isNotEmpty())
    {
        auto json = juce::JSON::parse (lastJsonLine);

        if (json.isObject())
        {
            bool success = static_cast<bool> (json.getProperty ("success", false));

            if (success)
            {
                // The Python script returns: {"success": true, "mapping": "path/to/mapping.json", "num_samples": N}
                // We need to load the mapping.json to get the actual slices
                auto mappingPathStr = json.getProperty ("mapping", "").toString();
                juce::File mappingFile;

                if (juce::File::isAbsolutePath (mappingPathStr))
                    mappingFile = juce::File (mappingPathStr);
                else
                    mappingFile = outputDir.getChildFile (mappingPathStr);

                writeSlicerLog ("Mapping file: " + mappingFile.getFullPathName()
                    + " exists=" + juce::String (mappingFile.existsAsFile() ? "true" : "false"));

                if (mappingFile.existsAsFile())
                {
                    auto mappingJson = juce::JSON::parse (mappingFile.loadFileAsString());

                    if (mappingJson.isObject())
                    {
                        auto samplesArray = mappingJson.getProperty ("samples", {});

                        if (samplesArray.isArray())
                        {
                            for (int i = 0; i < samplesArray.size(); ++i)
                            {
                                auto item = samplesArray[i];
                                if (! item.isObject())
                                    continue;

                                SliceInfo info;

                                auto filePath = item.getProperty ("file", "").toString();
                                if (filePath.isNotEmpty())
                                {
                                    if (juce::File::isAbsolutePath (filePath))
                                        info.file = juce::File (filePath);
                                    else
                                        info.file = outputDir.getChildFile (filePath);
                                }

                                info.rootNote     = static_cast<int> (item.getProperty ("root_note", 60));
                                info.velocityLow  = static_cast<int> (item.getProperty ("lo_vel", 0));
                                info.velocityHigh = static_cast<int> (item.getProperty ("hi_vel", 127));
                                info.name         = info.file.getFileNameWithoutExtension();

                                result.slices.push_back (info);
                            }
                        }
                    }

                    result.mappingFile = mappingFile;
                    result.success = ! result.slices.empty();
                }
                else
                {
                    result.errorMessage = "Mapping file not found: " + mappingFile.getFullPathName();
                }
            }
            else
            {
                result.errorMessage = json.getProperty ("error", "Unknown error").toString();
            }
        }
    }

    // Fallback: scan the output directory for WAV files
    if (! result.success && result.slices.empty())
    {
        auto samplesSubDir = outputDir.getChildFile ("samples");
        auto searchDir = samplesSubDir.isDirectory() ? samplesSubDir : outputDir;
        auto files = searchDir.findChildFiles (juce::File::findFiles, false, "*.wav");
        files.sort();

        int noteNum = (type == "melodic") ? 48 : 36;

        for (auto& f : files)
        {
            SliceInfo info;
            info.file = f;
            info.name = f.getFileNameWithoutExtension();
            info.rootNote = noteNum++;
            info.velocityLow = 0;
            info.velocityHigh = 127;
            result.slices.push_back (info);
        }

        result.success = ! result.slices.empty();
        if (! result.success)
            result.errorMessage = "No slices produced. Output:\n" + accumulatedOutput;
    }

    writeSlicerLog ("Result: success=" + juce::String (result.success ? "true" : "false")
        + " slices=" + juce::String (static_cast<int> (result.slices.size())));
    writeSlicerLog ("=== SLICE END ===\n");

    result.outputDir = outputDir;

    if (completionCallback)
        completionCallback (result);
}

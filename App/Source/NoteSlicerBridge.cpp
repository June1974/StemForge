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
        thread->waitForThreadToExit (10000);
        thread.reset();
    }
}

bool NoteSlicerBridge::isRunning() const
{
    return thread != nullptr && thread->isThreadRunning();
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

    juce::String command = juce::String ("python \"") + scriptFile.getFullPathName() + "\""
        " --input \"" + inputFile.getFullPathName() + "\""
        " --output \"" + outputDir.getFullPathName() + "\""
        " --type " + type;

    juce::ChildProcess process;
    bool started = process.start (command);

    SliceResult result;
    result.outputDir = outputDir;

    if (! started)
    {
        result.errorMessage = "Failed to start Python slice_notes.py process.";
        if (completionCallback)
            completionCallback (result);
        return;
    }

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

    if (lastJsonLine.isNotEmpty())
    {
        result = parseJsonResult (lastJsonLine, outputDir);
    }
    else
    {
        // Fallback: scan the output directory for WAV files
        auto files = outputDir.findChildFiles (juce::File::findFiles, false, "*.wav");
        files.sort();

        int noteNum = 36; // Start at C2 for percussive, C3 (48) for melodic
        if (type == "melodic")
            noteNum = 48;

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
            result.errorMessage = "No slices produced. Check Python output:\n" + accumulatedOutput;
    }

    result.outputDir = outputDir;

    if (completionCallback)
        completionCallback (result);
}

NoteSlicerBridge::SliceResult NoteSlicerBridge::SlicerThread::parseJsonResult (
    const juce::String& jsonStr, const juce::File& outDir)
{
    SliceResult result;
    result.outputDir = outDir;

    auto json = juce::JSON::parse (jsonStr);

    // Support both object with "slices" array and direct array
    juce::var slicesArray;

    if (json.isObject())
    {
        slicesArray = json.getProperty ("slices", {});
        if (json.hasProperty ("success"))
            result.success = static_cast<bool> (json.getProperty ("success", false));
        if (json.hasProperty ("error"))
            result.errorMessage = json.getProperty ("error", "").toString();
    }
    else if (json.isArray())
    {
        slicesArray = json;
    }

    if (slicesArray.isArray())
    {
        for (int i = 0; i < slicesArray.size(); ++i)
        {
            auto item = slicesArray[i];
            if (! item.isObject())
                continue;

            SliceInfo info;

            auto filePath = item.getProperty ("file", "").toString();
            if (filePath.isNotEmpty())
            {
                juce::File f (filePath);
                info.file = juce::File::isAbsolutePath (filePath) ? f : outDir.getChildFile (filePath);
            }

            info.rootNote     = static_cast<int> (item.getProperty ("root_note", 60));
            info.velocityLow  = static_cast<int> (item.getProperty ("velocity_low", 0));
            info.velocityHigh = static_cast<int> (item.getProperty ("velocity_high", 127));
            info.startTime    = static_cast<double> (item.getProperty ("start_time", 0.0));
            info.endTime      = static_cast<double> (item.getProperty ("end_time", 0.0));
            info.name         = item.getProperty ("name", "").toString();

            if (info.name.isEmpty())
                info.name = info.file.getFileNameWithoutExtension();

            result.slices.push_back (info);
        }

        result.success = ! result.slices.empty();
    }

    return result;
}

#include "AudioLoader.h"

AudioLoader::AudioLoader()
{
    formatManager.registerBasicFormats();
}

AudioLoader::LoadResult AudioLoader::loadFile (const juce::File& file)
{
    LoadResult result;

    if (! file.existsAsFile())
    {
        result.errorMessage = "File does not exist: " + file.getFullPathName();
        return result;
    }

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));

    if (reader == nullptr)
    {
        result.errorMessage = "Unsupported audio format or corrupted file: " + file.getFileName();
        return result;
    }

    auto numSamples = static_cast<int> (reader->lengthInSamples);
    auto numChannels = static_cast<int> (reader->numChannels);

    if (numSamples <= 0)
    {
        result.errorMessage = "Audio file contains no samples.";
        return result;
    }

    // Limit to ~10 minutes at 96kHz stereo to avoid memory issues
    constexpr juce::int64 maxSamples = 96000 * 60 * 10;
    if (reader->lengthInSamples > maxSamples)
    {
        result.errorMessage = "Audio file is too long (max ~10 minutes).";
        return result;
    }

    result.buffer.setSize (numChannels, numSamples);
    reader->read (&result.buffer, 0, numSamples, 0, true, true);

    result.sampleRate = reader->sampleRate;
    result.bitsPerSample = static_cast<int> (reader->bitsPerSample);
    result.success = true;

    return result;
}

bool AudioLoader::saveRegionToWav (const juce::AudioBuffer<float>& sourceBuffer,
                                   double sampleRate,
                                   juce::Range<juce::int64> sampleRange,
                                   const juce::File& outputFile)
{
    auto startSample = static_cast<int> (sampleRange.getStart());
    auto numSamples  = static_cast<int> (sampleRange.getLength());

    if (startSample < 0 || numSamples <= 0 ||
        startSample + numSamples > sourceBuffer.getNumSamples())
        return false;

    juce::AudioBuffer<float> region (sourceBuffer.getNumChannels(), numSamples);

    for (int ch = 0; ch < sourceBuffer.getNumChannels(); ++ch)
        region.copyFrom (ch, 0, sourceBuffer, ch, startSample, numSamples);

    return saveBufferToWav (region, sampleRate, outputFile);
}

bool AudioLoader::saveBufferToWav (const juce::AudioBuffer<float>& buffer,
                                   double sampleRate,
                                   const juce::File& outputFile)
{
    if (outputFile.exists())
        outputFile.deleteFile();

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatWriter> writer (
        wavFormat.createWriterFor (
            new juce::FileOutputStream (outputFile),
            sampleRate,
            static_cast<unsigned int> (buffer.getNumChannels()),
            24,
            {},
            0));

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

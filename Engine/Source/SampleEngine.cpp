#include "SampleEngine.h"

SampleEngine::SampleEngine()
{
    formatManager.registerBasicFormats();

    voices.reserve (kMaxPolyphony);
    for (int i = 0; i < kMaxPolyphony; ++i)
        voices.push_back (std::make_unique<Voice>());

    roundRobinCounters.fill (0);
}

SampleEngine::~SampleEngine() {}

bool SampleEngine::loadMapping (const juce::File& mappingJsonFile, const juce::File& samplesDir)
{
    if (! mappingJsonFile.existsAsFile())
    {
        DBG ("Mapping file not found: " + mappingJsonFile.getFullPathName());
        return false;
    }

    auto jsonText = mappingJsonFile.loadFileAsString();
    auto parsed = juce::JSON::parse (jsonText);

    // Support both formats:
    // 1. Direct array: [{"file": ..., "root_note": ...}, ...]
    // 2. Object with samples key: {"instrument": "...", "samples": [...]}
    juce::var samplesArray;

    if (parsed.isArray())
    {
        samplesArray = parsed;
    }
    else if (parsed.isObject())
    {
        samplesArray = parsed.getProperty ("samples", {});
    }

    if (! samplesArray.isArray())
    {
        DBG ("No valid samples array found in mapping.json");
        return false;
    }

    mappings.clear();

    auto* arr = samplesArray.getArray();
    if (arr == nullptr)
        return false;

    for (const auto& item : *arr)
    {
        auto* obj = item.getDynamicObject();
        if (obj == nullptr)
            continue;

        SampleMapping mapping;

        // Support both key naming conventions
        mapping.rootNote = static_cast<int> (obj->getProperty ("root_note"));

        // lo_note/hi_note (from slicer) or note_min/note_max (legacy)
        if (obj->hasProperty ("lo_note"))
        {
            mapping.noteMin = static_cast<int> (obj->getProperty ("lo_note"));
            mapping.noteMax = static_cast<int> (obj->getProperty ("hi_note"));
        }
        else
        {
            mapping.noteMin = static_cast<int> (obj->getProperty ("note_min"));
            mapping.noteMax = static_cast<int> (obj->getProperty ("note_max"));
        }

        // lo_vel/hi_vel or velocity_min/velocity_max
        if (obj->hasProperty ("lo_vel"))
        {
            mapping.velocityMin = static_cast<int> (obj->getProperty ("lo_vel"));
            mapping.velocityMax = static_cast<int> (obj->getProperty ("hi_vel"));
        }
        else
        {
            mapping.velocityMin = static_cast<int> (obj->getProperty ("velocity_min"));
            mapping.velocityMax = static_cast<int> (obj->getProperty ("velocity_max"));
        }

        // Ensure valid ranges
        if (mapping.noteMin == 0 && mapping.noteMax == 0)
        {
            mapping.noteMin = juce::jmax (0, mapping.rootNote - 2);
            mapping.noteMax = juce::jmin (127, mapping.rootNote + 2);
        }
        // Fix inverted ranges (bug in zone computation with duplicate notes)
        if (mapping.noteMin > mapping.noteMax)
            std::swap (mapping.noteMin, mapping.noteMax);
        // Ensure root note is within the zone
        if (mapping.rootNote < mapping.noteMin || mapping.rootNote > mapping.noteMax)
        {
            mapping.noteMin = juce::jmax (0, mapping.rootNote - 2);
            mapping.noteMax = juce::jmin (127, mapping.rootNote + 2);
        }
        if (mapping.velocityMax == 0)
            mapping.velocityMax = 127;

        mapping.roundRobinGroup = obj->hasProperty ("round_robin") ? static_cast<int> (obj->getProperty ("round_robin")) : 0;
        mapping.filename = obj->getProperty ("file").toString();

        if (mapping.filename.isEmpty())
            continue;

        // Load the audio file - try relative to samplesDir first, then relative to mapping file
        juce::File sampleFile = samplesDir.getChildFile (mapping.filename);
        if (! sampleFile.existsAsFile())
            sampleFile = mappingJsonFile.getParentDirectory().getChildFile (mapping.filename);

        if (! sampleFile.existsAsFile())
        {
            DBG ("Sample file not found: " + sampleFile.getFullPathName());
            continue;
        }

        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (sampleFile));
        if (reader == nullptr)
        {
            DBG ("Could not read sample: " + sampleFile.getFullPathName());
            continue;
        }

        mapping.buffer = std::make_unique<juce::AudioBuffer<float>> (
            static_cast<int> (reader->numChannels),
            static_cast<int> (reader->lengthInSamples));

        reader->read (mapping.buffer.get(), 0, static_cast<int> (reader->lengthInSamples), 0, true, true);

        DBG ("Loaded sample: " + mapping.filename + " root=" + juce::String (mapping.rootNote)
            + " range=" + juce::String (mapping.noteMin) + "-" + juce::String (mapping.noteMax));

        mappings.push_back (std::move (mapping));
    }

    DBG ("Loaded " + juce::String (mappings.size()) + " sample mappings");
    return ! mappings.empty();
}

void SampleEngine::setSampleRate (double newSampleRate)
{
    sampleRate = newSampleRate;
    for (auto& voice : voices)
        voice->setSampleRate (newSampleRate);
}

void SampleEngine::setPolyphony (int maxVoices)
{
    polyphony = juce::jlimit (1, kMaxPolyphony, maxVoices);
}

void SampleEngine::noteOn (int midiNote, float velocity)
{
    const auto* mapping = findBestMapping (midiNote, static_cast<int> (velocity * 127.0f));
    if (mapping == nullptr || mapping->buffer == nullptr)
        return;

    Voice* voice = findFreeVoice();
    if (voice == nullptr)
        voice = findVoiceToSteal();
    if (voice == nullptr)
        return;

    voice->setSampleRate (sampleRate);
    voice->setADSR (cachedAttack, cachedDecay, cachedSustain, cachedRelease);
    voice->setFilterEnvelope (cachedFilterEnvA, cachedFilterEnvD, cachedFilterEnvS, cachedFilterEnvR, cachedFilterEnvAmt);
    voice->setPitchEnvelope (cachedPitchEnvA, cachedPitchEnvD, cachedPitchEnvS, cachedPitchEnvR, cachedPitchEnvAmt);
    voice->setFilter (cachedFilterType, cachedFilterCutoff, cachedFilterReso);
    voice->setPitch (cachedCoarsePitch, cachedFinePitch);
    voice->startNote (midiNote, velocity, mapping->buffer.get(), mapping->rootNote);
}

void SampleEngine::noteOff (int midiNote)
{
    for (auto& voice : voices)
    {
        if (voice->isPlayingNote (midiNote))
            voice->stopNote();
    }
}

void SampleEngine::allNotesOff()
{
    for (auto& voice : voices)
        voice->reset();
}

void SampleEngine::handlePitchWheel (int wheelValue)
{
    pitchBendValue = (static_cast<float> (wheelValue) - 8192.0f) / 8192.0f;
}

void SampleEngine::handleController (int controllerNumber, int controllerValue)
{
    if (controllerNumber == 1) // Mod wheel
        modWheelValue = static_cast<float> (controllerValue) / 127.0f;
    else if (controllerNumber == 123) // All notes off
        allNotesOff();
}

void SampleEngine::handleAftertouch (int /*noteNumber*/, int aftertouchVal)
{
    aftertouchValue = static_cast<float> (aftertouchVal) / 127.0f;
}

void SampleEngine::handleChannelPressure (int pressure)
{
    aftertouchValue = static_cast<float> (pressure) / 127.0f;
}

void SampleEngine::setADSR (float attack, float decay, float sustain, float release)
{
    cachedAttack  = attack;
    cachedDecay   = decay;
    cachedSustain = sustain;
    cachedRelease = release;
}

void SampleEngine::setFilterEnvelope (float attack, float decay, float sustain, float release, float amount)
{
    cachedFilterEnvA   = attack;
    cachedFilterEnvD   = decay;
    cachedFilterEnvS   = sustain;
    cachedFilterEnvR   = release;
    cachedFilterEnvAmt = amount;
}

void SampleEngine::setPitchEnvelope (float attack, float decay, float sustain, float release, float amount)
{
    cachedPitchEnvA   = attack;
    cachedPitchEnvD   = decay;
    cachedPitchEnvS   = sustain;
    cachedPitchEnvR   = release;
    cachedPitchEnvAmt = amount;
}

void SampleEngine::setFilter (FilterEngine::Type type, float cutoff, float resonance)
{
    cachedFilterType   = type;
    cachedFilterCutoff = cutoff;
    cachedFilterReso   = resonance;
}

void SampleEngine::setPitch (float coarseSemitones, float fineCents)
{
    cachedCoarsePitch = coarseSemitones;
    cachedFinePitch   = fineCents;
}

void SampleEngine::processBlock (juce::AudioBuffer<float>& buffer)
{
    auto numSamples = buffer.getNumSamples();

    for (auto& voice : voices)
    {
        if (voice->isActive())
            voice->processBlock (buffer, 0, numSamples);
    }
}

int SampleEngine::getActiveVoiceCount() const
{
    int count = 0;
    for (const auto& voice : voices)
    {
        if (voice->isActive())
            ++count;
    }
    return count;
}

const SampleEngine::SampleMapping* SampleEngine::findBestMapping (int midiNote, int velocity)
{
    // Collect all matching mappings
    std::vector<const SampleMapping*> candidates;

    for (const auto& m : mappings)
    {
        if (midiNote >= m.noteMin && midiNote <= m.noteMax
            && velocity >= m.velocityMin && velocity <= m.velocityMax)
        {
            candidates.push_back (&m);
        }
    }

    if (candidates.empty())
        return nullptr;

    if (candidates.size() == 1)
        return candidates[0];

    // Group by round-robin and select by counter
    int noteIndex = juce::jlimit (0, 127, midiNote);
    int rrIndex = roundRobinCounters[static_cast<size_t> (noteIndex)] % static_cast<int> (candidates.size());
    roundRobinCounters[static_cast<size_t> (noteIndex)]++;

    return candidates[static_cast<size_t> (rrIndex)];
}

Voice* SampleEngine::findFreeVoice()
{
    int activeCount = 0;
    Voice* freeVoice = nullptr;

    for (auto& voice : voices)
    {
        if (voice->isActive())
        {
            ++activeCount;
        }
        else if (freeVoice == nullptr && activeCount < polyphony)
        {
            freeVoice = voice.get();
        }
    }

    if (activeCount >= polyphony)
        return nullptr;

    return freeVoice;
}

Voice* SampleEngine::findVoiceToSteal()
{
    // Steal the first active voice (simple strategy - oldest voice)
    for (auto& voice : voices)
    {
        if (voice->isActive())
            return voice.get();
    }
    return nullptr;
}

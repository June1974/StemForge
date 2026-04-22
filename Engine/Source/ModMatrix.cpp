#include "ModMatrix.h"

ModMatrix::ModMatrix()
{
    for (auto& slot : slots)
    {
        slot.source = Source::None;
        slot.dest   = Destination::None;
        slot.amount = 0.0f;
    }
}

void ModMatrix::setSlot (int index, Source src, Destination dst, float amount)
{
    if (index >= 0 && index < kNumSlots)
    {
        slots[static_cast<size_t> (index)].source = src;
        slots[static_cast<size_t> (index)].dest   = dst;
        slots[static_cast<size_t> (index)].amount = juce::jlimit (-1.0f, 1.0f, amount);
    }
}

ModMatrix::Slot ModMatrix::getSlot (int index) const
{
    if (index >= 0 && index < kNumSlots)
        return slots[static_cast<size_t> (index)];

    return {};
}

void ModMatrix::process (const SourceValues& sources)
{
    destValues = {};

    for (const auto& slot : slots)
    {
        if (slot.source == Source::None || slot.dest == Destination::None)
            continue;

        float srcVal = getSourceValue (slot.source, sources);
        float modVal = srcVal * slot.amount;
        addToDestination (slot.dest, modVal);
    }
}

void ModMatrix::addParameterLayout (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    auto sourceNames = juce::StringArray { "None", "LFO1", "LFO2", "FilterEnv", "PitchEnv",
                                            "Velocity", "Aftertouch", "ModWheel", "PitchBend", "KeyTrack" };
    auto destNames   = juce::StringArray { "None", "Volume", "Pan", "Pitch", "FilterCutoff",
                                            "FilterReso", "LFO1Rate", "LFO1Depth", "ReverbMix", "DelayTime", "SampleStart" };

    for (int i = 0; i < kNumSlots; ++i)
    {
        auto prefix = "mod" + juce::String (i + 1) + "_";

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { prefix + "source", 1 }, prefix + "Source", sourceNames, 0));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { prefix + "dest", 1 }, prefix + "Destination", destNames, 0));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { prefix + "amount", 1 }, prefix + "Amount",
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    }
}

void ModMatrix::updateFromValueTree (juce::AudioProcessorValueTreeState& vts)
{
    for (int i = 0; i < kNumSlots; ++i)
    {
        auto prefix = "mod" + juce::String (i + 1) + "_";

        auto* srcParam = dynamic_cast<juce::AudioParameterChoice*> (vts.getParameter (prefix + "source"));
        auto* dstParam = dynamic_cast<juce::AudioParameterChoice*> (vts.getParameter (prefix + "dest"));
        auto* amtParam = vts.getRawParameterValue (prefix + "amount");

        if (srcParam != nullptr && dstParam != nullptr && amtParam != nullptr)
        {
            slots[static_cast<size_t> (i)].source = static_cast<Source> (srcParam->getIndex());
            slots[static_cast<size_t> (i)].dest   = static_cast<Destination> (dstParam->getIndex());
            slots[static_cast<size_t> (i)].amount  = amtParam->load();
        }
    }
}

juce::String ModMatrix::getSourceName (Source s)
{
    switch (s)
    {
        case Source::None:       return "None";
        case Source::LFO1:       return "LFO1";
        case Source::LFO2:       return "LFO2";
        case Source::FilterEnv:  return "FilterEnv";
        case Source::PitchEnv:   return "PitchEnv";
        case Source::Velocity:   return "Velocity";
        case Source::Aftertouch: return "Aftertouch";
        case Source::ModWheel:   return "ModWheel";
        case Source::PitchBend:  return "PitchBend";
        case Source::KeyTrack:   return "KeyTrack";
        default:                 return "None";
    }
}

juce::String ModMatrix::getDestinationName (Destination d)
{
    switch (d)
    {
        case Destination::None:         return "None";
        case Destination::Volume:       return "Volume";
        case Destination::Pan:          return "Pan";
        case Destination::Pitch:        return "Pitch";
        case Destination::FilterCutoff: return "FilterCutoff";
        case Destination::FilterReso:   return "FilterReso";
        case Destination::LFO1Rate:     return "LFO1Rate";
        case Destination::LFO1Depth:    return "LFO1Depth";
        case Destination::ReverbMix:    return "ReverbMix";
        case Destination::DelayTime:    return "DelayTime";
        case Destination::SampleStart:  return "SampleStart";
        default:                        return "None";
    }
}

float ModMatrix::getSourceValue (Source src, const SourceValues& sources) const
{
    switch (src)
    {
        case Source::LFO1:       return sources.lfo1;
        case Source::LFO2:       return sources.lfo2;
        case Source::FilterEnv:  return sources.filterEnv;
        case Source::PitchEnv:   return sources.pitchEnv;
        case Source::Velocity:   return sources.velocity;
        case Source::Aftertouch: return sources.aftertouch;
        case Source::ModWheel:   return sources.modWheel;
        case Source::PitchBend:  return sources.pitchBend;
        case Source::KeyTrack:   return sources.keyTrack;
        default:                 return 0.0f;
    }
}

void ModMatrix::addToDestination (Destination dst, float value)
{
    switch (dst)
    {
        case Destination::Volume:       destValues.volume       += value; break;
        case Destination::Pan:          destValues.pan          += value; break;
        case Destination::Pitch:        destValues.pitch        += value; break;
        case Destination::FilterCutoff: destValues.filterCutoff += value; break;
        case Destination::FilterReso:   destValues.filterReso   += value; break;
        case Destination::LFO1Rate:     destValues.lfo1Rate     += value; break;
        case Destination::LFO1Depth:    destValues.lfo1Depth    += value; break;
        case Destination::ReverbMix:    destValues.reverbMix    += value; break;
        case Destination::DelayTime:    destValues.delayTime    += value; break;
        case Destination::SampleStart:  destValues.sampleStart  += value; break;
        default: break;
    }
}

#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

class PitchShifter
{
public:
    PitchShifter() = default;

    void setCoarsePitch (float semitones)
    {
        coarseSemitones = semitones;
        recalculateRatio();
    }

    void setFinePitch (float cents)
    {
        fineCents = cents;
        recalculateRatio();
    }

    void setModulation (float semitones)
    {
        modSemitones = semitones;
        recalculateRatio();
    }

    double getRatio() const { return pitchRatio; }

    static double calculateRatio (int rootNote, int playedNote, float coarseST, float fineCT, float modST)
    {
        double totalSemitones = static_cast<double> (playedNote - rootNote)
                              + static_cast<double> (coarseST)
                              + static_cast<double> (fineCT) / 100.0
                              + static_cast<double> (modST);
        return std::pow (2.0, totalSemitones / 12.0);
    }

private:
    float coarseSemitones = 0.0f;
    float fineCents       = 0.0f;
    float modSemitones    = 0.0f;
    double pitchRatio     = 1.0;

    void recalculateRatio()
    {
        double totalSemitones = static_cast<double> (coarseSemitones)
                              + static_cast<double> (fineCents) / 100.0
                              + static_cast<double> (modSemitones);
        pitchRatio = std::pow (2.0, totalSemitones / 12.0);
    }
};

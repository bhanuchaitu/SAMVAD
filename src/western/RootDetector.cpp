// ============================================================================
// SAMVAD — RootDetector.cpp
// Chord root detection via interval stacking and bass note heuristics
// ============================================================================
#include "samvad/western/RootDetector.h"
#include "samvad/western/PitchClassSet.h"
#include <algorithm>
#include <cmath>

namespace samvad
{

    PitchClass RootDetector::detect(const PitchClassSet &pcs) const
    {
        if (pcs.count() == 0)
        {
            lastConfidence_ = 0.0f;
            return PitchClass::C;
        }

        PitchClass bestRoot = PitchClass::C;
        float bestScore = -1.0f;

        for (int i = 0; i < NUM_PITCH_CLASSES; ++i)
        {
            auto candidate = static_cast<PitchClass>(i);
            if (!pcs.has(candidate))
                continue;

            float score = scoreCandidate(pcs, candidate);
            if (score > bestScore)
            {
                bestScore = score;
                bestRoot = candidate;
            }
        }

        lastConfidence_ = bestScore;
        return bestRoot;
    }

    PitchClass RootDetector::detect(const PitchClassSet &pcs, PitchClass bassNote) const
    {
        if (pcs.count() == 0)
        {
            lastConfidence_ = 0.0f;
            return bassNote;
        }

        // Score all candidates, but give bass note a boost
        PitchClass bestRoot = bassNote;
        float bestScore = -1.0f;

        for (int i = 0; i < NUM_PITCH_CLASSES; ++i)
        {
            auto candidate = static_cast<PitchClass>(i);
            if (!pcs.has(candidate))
                continue;

            float score = scoreCandidate(pcs, candidate);

            // Bass note boost: the bass note is likely the root unless it's
            // an inversion. Give it a significant but not overwhelming bonus.
            if (candidate == bassNote)
            {
                score += 0.3f;
            }

            if (score > bestScore)
            {
                bestScore = score;
                bestRoot = candidate;
            }
        }

        lastConfidence_ = std::min(bestScore, 1.0f);
        return bestRoot;
    }

    float RootDetector::lastConfidence() const
    {
        return lastConfidence_;
    }

    float RootDetector::scoreCandidate(const PitchClassSet &pcs, PitchClass candidate) const
    {
        float score = 0.0f;
        int root = static_cast<int>(candidate);

        // Check for intervals above the candidate root
        // Perfect fifth (+7 semitones) — strongest indicator of root
        if (pcs.has(static_cast<PitchClass>((root + 7) % 12)))
        {
            score += 0.4f;
        }

        // Major third (+4 semitones)
        if (pcs.has(static_cast<PitchClass>((root + 4) % 12)))
        {
            score += 0.25f;
        }

        // Minor third (+3 semitones)
        if (pcs.has(static_cast<PitchClass>((root + 3) % 12)))
        {
            score += 0.2f;
        }

        // Major seventh (+11 semitones) — implies this note is the root
        if (pcs.has(static_cast<PitchClass>((root + 11) % 12)))
        {
            score += 0.1f;
        }

        // Minor seventh (+10 semitones)
        if (pcs.has(static_cast<PitchClass>((root + 10) % 12)))
        {
            score += 0.1f;
        }

        // Penalize: if there's a perfect fourth above (+5), this might be the 5th
        // of the note a fourth above, not a root itself.
        if (pcs.has(static_cast<PitchClass>((root + 5) % 12)))
        {
            // Having a 4th above is ambiguous (could be sus4 or just a voicing)
            // Mild penalty only if no 3rd is present
            if (!pcs.has(static_cast<PitchClass>((root + 4) % 12)) &&
                !pcs.has(static_cast<PitchClass>((root + 3) % 12)))
            {
                score -= 0.05f;
            }
        }

        // Tritone presence: weaker root candidate
        if (pcs.has(static_cast<PitchClass>((root + 6) % 12)))
        {
            // Tritone often appears in dominant 7 chords
            score += 0.05f;
        }

        return score;
    }

} // namespace samvad

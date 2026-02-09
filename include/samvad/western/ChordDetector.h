// ============================================================================
// SAMVAD — Chord Detector (Western Brain)
// Detects chords from pitch class sets using template matching
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <memory>

namespace samvad
{

    /// Western Brain — analyzes vertical harmony (chords).
    /// Uses template matching against 200+ chord types, with root detection
    /// and inversion analysis.
    class ChordDetector
    {
    public:
        ChordDetector();
        ~ChordDetector();

        /// Detect the best-matching chord for the given pitch class set.
        [[nodiscard]] Chord detect(const PitchClassSet &notes) const;

        /// Detect with bass note hint (for inversion detection).
        [[nodiscard]] Chord detect(const PitchClassSet &notes, PitchClass bassNote) const;

        /// Detect and return top N candidates ranked by confidence.
        [[nodiscard]] std::vector<Chord> detectTopN(const PitchClassSet &notes,
                                                    int n = 3,
                                                    PitchClass bassNote = PitchClass::C) const;

    private:
        Chord matchBestTemplate(const PitchClassSet &notes, PitchClass root) const;
        float computeMatchScore(const PitchClassSet &input, const PitchClassSet &templatePCS) const;

        class Impl;
        std::unique_ptr<Impl> pImpl_;
    };

} // namespace samvad

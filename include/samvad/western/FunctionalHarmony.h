// ============================================================================
// SAMVAD — Functional Harmony Analyzer
// Roman numeral analysis (I, IV, V, ii, vi, etc.)
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <string>
#include <vector>
#include <optional>

namespace samvad
{

    /// Analyzes chords in the context of a key for functional harmony.
    class FunctionalHarmony
    {
    public:
        FunctionalHarmony();

        /// Set the current key for analysis.
        void setKey(PitchClass keyRoot, bool isMinor = false);

        /// Get the Roman numeral for a chord in the current key.
        [[nodiscard]] std::string getRomanNumeral(const Chord &chord) const;

        /// Detect key from a sequence of chords (Krumhansl-Schmuckler-like).
        [[nodiscard]] PitchClass detectKey(const std::vector<Chord> &chords,
                                           bool *outIsMinor = nullptr) const;

        /// Get the current key.
        [[nodiscard]] PitchClass getKeyRoot() const;
        [[nodiscard]] bool isMinorKey() const;

    private:
        /// Get the scale degree (0-11) of a chord root relative to the key.
        int getScaleDegree(PitchClass chordRoot) const;

        PitchClass keyRoot_ = PitchClass::C;
        bool isMinor_ = false;
    };

} // namespace samvad

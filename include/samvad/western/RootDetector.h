// ============================================================================
// SAMVAD — Root Detector
// Determines chord root from a set of pitch classes
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <optional>

namespace samvad
{

    /// Detects the root note of a chord from its pitch class set.
    /// Uses multiple heuristics: bass note, interval stacking, fifth-based detection.
    class RootDetector
    {
    public:
        /// Detect the most likely root note given a PCS.
        [[nodiscard]] PitchClass detect(const PitchClassSet &pcs) const;

        /// Detect root with bass note hint.
        [[nodiscard]] PitchClass detect(const PitchClassSet &pcs,
                                        PitchClass bassNote) const;

        /// Get confidence of root detection (0.0–1.0).
        [[nodiscard]] float lastConfidence() const;

    private:
        /// Score a candidate root by checking for thirds and fifths above it.
        float scoreCandidate(const PitchClassSet &pcs, PitchClass candidate) const;

        mutable float lastConfidence_ = 0.0f;
    };

} // namespace samvad

// ============================================================================
// SAMVAD — Pitch Class Set Operations
// Utility functions for pitch class set analysis
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>

namespace samvad
{

  namespace pcs
  {

    /// Convert a vector of MIDI note numbers to a PitchClassSet.
    PitchClassSet fromMidiNotes(const std::vector<uint8_t> &notes);

    /// Convert a PitchClassSet to a sorted vector of PitchClass values.
    std::vector<PitchClass> toVector(const PitchClassSet &pcs);

    /// Get the interval vector (how many semitones between each adjacent pitch class).
    std::vector<int> intervalVector(const PitchClassSet &pcs);

    /// Compute the "normal form" of a pitch class set (most compact rotation).
    PitchClassSet normalForm(const PitchClassSet &pcs);

    /// Compute Forte's prime form of a PCS.
    PitchClassSet primeForm(const PitchClassSet &pcs);

    /// Compute the complement of a PCS (all 12 notes minus the set).
    PitchClassSet complement(const PitchClassSet &pcs);

    /// Check if pcs_a is a subset of pcs_b.
    bool isSubset(const PitchClassSet &a, const PitchClassSet &b);

    /// Jaccard similarity between two pitch class sets (intersection / union).
    float jaccardSimilarity(const PitchClassSet &a, const PitchClassSet &b);

  } // namespace pcs
} // namespace samvad

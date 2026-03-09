// ============================================================================
// SAMVAD — HandSeparator.h  (Phase 2)
// Separates active notes into left-hand and right-hand pitch-class sets
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <array>
#include <cstdint>

namespace samvad
{

  struct HandSeparationResult
  {
    PitchClassSet leftPCS;  // Left-hand pitch classes
    PitchClassSet rightPCS; // Right-hand pitch classes
    uint8_t splitMidiNote;  // Note boundary (last LH note)
    float confidence;       // 0–1

    std::vector<uint8_t> leftNotes; // MIDI note numbers
    std::vector<uint8_t> rightNotes;
  };

  class HandSeparator
  {
  public:
    explicit HandSeparator(uint8_t defaultSplit = 60); // C4

    // ---- Configuration --------------------------------------------------

    /// Override the fixed split point (MIDI note).
    void setDefaultSplitPoint(uint8_t midiNote);

    /// Allow adaptive split based on density clustering.
    void setAdaptive(bool adaptive);

    // ---- Analysis -------------------------------------------------------

    /// Separate an unordered set of active MIDI notes.
    [[nodiscard]] HandSeparationResult separate(
        const std::vector<uint8_t> &activeNotes) const;

    /// Convenience: separate from an ActiveNoteState bitmask.
    [[nodiscard]] HandSeparationResult separateFromPCS(
        const PitchClassSet &pcs,
        uint8_t tonicOffset = 0) const;

    // ---- Helpers --------------------------------------------------------

    /// Guess split point by finding the largest gap in a sorted note list.
    [[nodiscard]] static uint8_t gapSplitPoint(
        const std::vector<uint8_t> &sortedNotes);

  private:
    uint8_t splitPoint_ = 60;
    bool adaptive_ = true;
  };

} // namespace samvad

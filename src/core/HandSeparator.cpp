// ============================================================================
// SAMVAD — HandSeparator.cpp  (Phase 2)
// ============================================================================
#include "samvad/core/HandSeparator.h"
#include <algorithm>
#include <numeric>
#include <cmath>

namespace samvad
{

  HandSeparator::HandSeparator(uint8_t defaultSplit)
      : splitPoint_(defaultSplit)
  {
  }

  void HandSeparator::setDefaultSplitPoint(uint8_t midiNote)
  {
    splitPoint_ = midiNote;
  }

  void HandSeparator::setAdaptive(bool adaptive)
  {
    adaptive_ = adaptive;
  }

  HandSeparationResult HandSeparator::separate(
      const std::vector<uint8_t> &activeNotes) const
  {
    HandSeparationResult result;
    result.confidence = 0.0f;

    if (activeNotes.empty())
    {
      result.splitMidiNote = splitPoint_;
      return result;
    }

    // Sort notes ascending
    std::vector<uint8_t> sorted = activeNotes;
    std::sort(sorted.begin(), sorted.end());

    // Choose split point
    uint8_t split = splitPoint_;
    if (adaptive_ && sorted.size() >= 3)
    {
      uint8_t adaptiveSplit = gapSplitPoint(sorted);
      // Blend: if the adaptive split is close to splitPoint_ use it
      if (std::abs(static_cast<int>(adaptiveSplit) -
                   static_cast<int>(splitPoint_)) <= 24)
      {
        split = adaptiveSplit;
      }
    }

    result.splitMidiNote = split;

    // Partition
    for (uint8_t n : sorted)
    {
      if (n < split)
      {
        result.leftNotes.push_back(n);
        result.leftPCS.set(static_cast<PitchClass>(n % 12));
      }
      else
      {
        result.rightNotes.push_back(n);
        result.rightPCS.set(static_cast<PitchClass>(n % 12));
      }
    }

    // Confidence: if both hands have notes and there is a clear gap
    if (!result.leftNotes.empty() && !result.rightNotes.empty())
    {
      int gap = static_cast<int>(result.rightNotes.front()) -
                static_cast<int>(result.leftNotes.back());
      // Gap of 12 = full octave: very confident
      result.confidence = std::clamp(static_cast<float>(gap) / 12.0f,
                                     0.0f, 1.0f);
    }
    else
    {
      // All notes on one hand — moderate confidence
      result.confidence = 0.4f;
    }

    return result;
  }

  HandSeparationResult HandSeparator::separateFromPCS(
      const PitchClassSet &pcs, uint8_t tonicOffset) const
  {
    std::vector<uint8_t> notes;
    for (int pc = 0; pc < 12; ++pc)
      if (pcs.has(static_cast<PitchClass>(pc)))
        // Place in octave 4 for the purpose of separation
        notes.push_back(static_cast<uint8_t>(60 + ((pc - tonicOffset + 12) % 12)));
    return separate(notes);
  }

  uint8_t HandSeparator::gapSplitPoint(
      const std::vector<uint8_t> &sortedNotes)
  {
    if (sortedNotes.size() < 2)
      return 60;

    int maxGap = 0;
    uint8_t splitAfter = sortedNotes.front();

    for (size_t i = 0; i + 1 < sortedNotes.size(); ++i)
    {
      int gap = static_cast<int>(sortedNotes[i + 1]) -
                static_cast<int>(sortedNotes[i]);
      if (gap > maxGap)
      {
        maxGap = gap;
        splitAfter = sortedNotes[i];
      }
    }

    // Split point is the note just above the largest gap
    return static_cast<uint8_t>(splitAfter + 1);
  }

} // namespace samvad

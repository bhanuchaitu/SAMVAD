// ============================================================================
// SAMVAD — HarmonicBedExtractor Implementation (Phase 4 — Stage 2)
// Builds PitchClassSet windows from transcribed notes, feeds ChordDetector.
// ============================================================================

#include "samvad/transcription/HarmonicBedExtractor.h"
#include "samvad/western/ChordDetector.h"
#include "samvad/western/KeyDetector.h"

#include <algorithm>
#include <cmath>

namespace samvad::transcription
{

  HarmonicBedExtractor::HarmonicBedExtractor() = default;
  HarmonicBedExtractor::~HarmonicBedExtractor() = default;

  void HarmonicBedExtractor::configure(const HarmonicBedConfig &config)
  {
    config_ = config;
  }

  // ========================================================================
  // Build PitchClassSet from transcribed notes in a time window
  // ========================================================================

  PitchClassSet HarmonicBedExtractor::buildPCS(
      const std::vector<TranscribedNote> &notes,
      double windowStart, double windowEnd) const
  {
    PitchClassSet pcs;
    for (const auto &n : notes)
    {
      // Note overlaps window if note.start < window.end AND note.end > window.start
      if (n.startSec < windowEnd && n.endSec > windowStart &&
          n.confidence >= config_.minNoteConfidence)
      {
        auto pc = static_cast<PitchClass>(n.pitchMidi % 12);
        pcs.set(pc);
      }
    }
    return pcs;
  }

  PitchClass HarmonicBedExtractor::findBassNote(
      const std::vector<TranscribedNote> &notes,
      double windowStart, double windowEnd) const
  {
    int lowestMidi = 128;
    for (const auto &n : notes)
    {
      if (n.startSec < windowEnd && n.endSec > windowStart &&
          n.confidence >= config_.minNoteConfidence &&
          n.pitchMidi < lowestMidi)
      {
        lowestMidi = n.pitchMidi;
      }
    }
    if (lowestMidi >= 128)
      return PitchClass::C;
    return static_cast<PitchClass>(lowestMidi % 12);
  }

  // ========================================================================
  // Extract from transcribed notes
  // ========================================================================

  HarmonicBedResult HarmonicBedExtractor::extract(
      const std::vector<TranscribedNote> &notes,
      double totalDurationSec)
  {
    HarmonicBedResult result;
    ChordDetector detector;

    double windowStart = 0.0;
    while (windowStart < totalDurationSec)
    {
      double windowEnd = std::min(windowStart + config_.windowSizeSec,
                                  totalDurationSec);

      PitchClassSet pcs = buildPCS(notes, windowStart, windowEnd);
      PitchClass bass = findBassNote(notes, windowStart, windowEnd);

      HarmonicSlice slice;
      slice.startSec = windowStart;
      slice.endSec = windowEnd;
      slice.pitchClasses = pcs;
      slice.bassNote = bass;

      if (pcs.count() >= 2)
      {
        // Detect chord
        if (config_.topNCandidates > 1)
        {
          slice.candidates = detector.detectTopN(
              pcs, config_.topNCandidates, bass);
          if (!slice.candidates.empty())
          {
            slice.chord = slice.candidates[0];
            slice.confidence = slice.chord.confidence;
          }
        }
        else
        {
          slice.chord = detector.detect(pcs, bass);
          slice.confidence = slice.chord.confidence;
        }
      }
      else
      {
        slice.confidence = 0.0f;
      }

      result.slices.push_back(slice);
      windowStart += config_.hopSizeSec;
    }

    return result;
  }

  HarmonicBedResult HarmonicBedExtractor::extractWithKey(
      const std::vector<TranscribedNote> &notes,
      double totalDurationSec)
  {
    auto result = extract(notes, totalDurationSec);

    // Estimate key from chord timeline
    auto chordTimeline = result.toChordTimeline();
    if (!chordTimeline.empty())
    {
      // Use pitch class histogram from notes
      std::array<int, 12> histogram{};
      for (const auto &n : notes)
      {
        histogram[n.pitchMidi % 12]++;
      }

      // Simple key estimation: find pitch class with highest count
      int maxCount = 0;
      int keyRoot = 0;
      for (int i = 0; i < 12; ++i)
      {
        if (histogram[i] > maxCount)
        {
          maxCount = histogram[i];
          keyRoot = i;
        }
      }

      result.estimatedKeyRoot = keyRoot;
      // Simple major/minor heuristic: check minor third
      int minorThird = (keyRoot + 3) % 12;
      int majorThird = (keyRoot + 4) % 12;
      result.estimatedMinor = histogram[minorThird] > histogram[majorThird];

      auto pc = static_cast<PitchClass>(keyRoot);
      result.estimatedKeyName = std::string(pitchClassName(pc)) +
                                (result.estimatedMinor ? " minor" : " major");
    }

    return result;
  }

  // ========================================================================
  // Convert to analysis-compatible timeline
  // ========================================================================

  std::vector<analysis::TimedChordResult> HarmonicBedResult::toChordTimeline() const
  {
    std::vector<analysis::TimedChordResult> timeline;
    timeline.reserve(slices.size());

    for (const auto &slice : slices)
    {
      if (slice.chord.isValid())
      {
        analysis::TimedChordResult tcr;
        tcr.startSec = slice.startSec;
        tcr.endSec = slice.endSec;
        tcr.chord = slice.chord;
        tcr.confidence = slice.confidence;
        timeline.push_back(tcr);
      }
    }

    return timeline;
  }

} // namespace samvad::transcription

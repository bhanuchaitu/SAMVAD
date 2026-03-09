// ============================================================================
// SAMVAD — HarmonicBedExtractor (Phase 4: Exact Note Pipeline — Stage 2)
// Takes polyphonic transcription output and builds time-windowed
// PitchClassSets for chord detection via the existing ChordDetector.
// ============================================================================
#pragma once

#include "samvad/transcription/AudioTranscriber.h"
#include "samvad/analysis/MidiFileAnalyzer.h"
#include "samvad/common/MusicTypes.h"

#include <vector>

namespace samvad::transcription
{

  // ========================================================================
  // Configuration
  // ========================================================================

  struct HarmonicBedConfig
  {
    double windowSizeSec = 0.5;     ///< chord analysis window (seconds)
    double hopSizeSec = 0.25;       ///< advance per step (seconds)
    double minNoteConfidence = 0.3; ///< ignore notes below this
    bool weightByVelocity = true;   ///< weight pitch classes by velocity
    bool weightByDuration = true;   ///< weight by note overlap
    int topNCandidates = 3;         ///< return top-N chord candidates per window
  };

  // ========================================================================
  // Output structures
  // ========================================================================

  /// A single chord detection result bound to a time window.
  struct HarmonicSlice
  {
    double startSec;
    double endSec;
    Chord chord;
    float confidence;
    PitchClassSet pitchClasses;          ///< active pitch classes in window
    PitchClass bassNote = PitchClass::C; ///< lowest sounding pitch class
    std::vector<Chord> candidates;       ///< top-N alternatives
  };

  /// Full harmonic bed analysis result.
  struct HarmonicBedResult
  {
    std::vector<HarmonicSlice> slices;

    /// Convert to MidiFileAnalyzer-compatible timeline.
    [[nodiscard]] std::vector<analysis::TimedChordResult>
    toChordTimeline() const;

    /// Get estimated key from chord distribution.
    int estimatedKeyRoot = 0;
    bool estimatedMinor = false;
    std::string estimatedKeyName;
  };

  // ========================================================================
  // HarmonicBedExtractor
  // ========================================================================

  class HarmonicBedExtractor
  {
  public:
    HarmonicBedExtractor();
    ~HarmonicBedExtractor();

    /// Configure the extractor.
    void configure(const HarmonicBedConfig &config);

    /// Extract harmonic bed from transcribed notes.
    [[nodiscard]] HarmonicBedResult extract(
        const std::vector<TranscribedNote> &notes,
        double totalDurationSec);

    /// Extract and also estimate global key.
    [[nodiscard]] HarmonicBedResult extractWithKey(
        const std::vector<TranscribedNote> &notes,
        double totalDurationSec);

  private:
    HarmonicBedConfig config_;

    /// Build PitchClassSet for a time window from overlapping notes.
    PitchClassSet buildPCS(const std::vector<TranscribedNote> &notes,
                           double windowStart, double windowEnd) const;

    /// Find the lowest sounding note in a window.
    PitchClass findBassNote(const std::vector<TranscribedNote> &notes,
                            double windowStart, double windowEnd) const;
  };

} // namespace samvad::transcription

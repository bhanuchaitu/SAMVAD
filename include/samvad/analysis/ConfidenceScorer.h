// ============================================================================
// ConfidenceScorer.h — SAMVAD Phase 3.4
// Multi-factor confidence scoring for chord and raga detections.
// Aggregates: raw detector confidence × beat alignment × duration weight ×
//             harmonic plausibility × algorithm consensus.
// Color-codes results: green (high) / amber (medium) / red (low).
// ============================================================================
#pragma once

#include <string>
#include "samvad/common/MusicTypes.h"

namespace samvad::analysis
{

  enum class ConfidenceLevel
  {
    High,   ///< score >= highThreshold  (green)
    Medium, ///< score >= medThreshold   (amber)
    Low     ///< score <  medThreshold   (red)
  };

  /// Factors that influence the composite confidence score.
  struct ConfidenceFactors
  {
    /// Fraction of the window the detection was sustained (0–1).
    /// Longer = more reliable.
    float durationWeight = 1.0f;

    /// 1.0 if the chord onset falls on a strong beat, 0.5 if weak or off-beat.
    float beatAlignmentScore = 1.0f;

    /// How well the root/quality fit the currently detected key (0–1).
    float harmonicFitScore = 1.0f;

    /// Agreement fraction across multiple internal detectors (0–1).
    /// E.g. 0.75 if 3 of 4 sub-detectors agree on the same chord.
    float algorithmConsensus = 1.0f;

    /// MIDI velocity proxy (velocity / 127, clamped 0–1).
    float velocityWeight = 1.0f;
  };

  struct ConfidenceScore
  {
    float score; ///< composite 0.0–1.0
    ConfidenceLevel level;
    std::string colorHex;    ///< "#4CAF50" / "#FF9800" / "#F44336"
    std::string description; ///< e.g. "High confidence" / "Low — weak beat"
    ConfidenceFactors factors;
  };

  // ============================================================================
  // ConfidenceScorer
  // ============================================================================

  class ConfidenceScorer
  {
  public:
    ConfidenceScorer() = default;

    // -----------------------------------------------------------------------
    // Primary scoring API
    // -----------------------------------------------------------------------

    /// Score a chord detection result.
    ConfidenceScore scoreChord(const Chord &chord,
                               const ConfidenceFactors &factors) const;

    /// Score a raga detection result.
    ConfidenceScore scoreRaga(const RagaDetectionResult &raga,
                              const ConfidenceFactors &factors) const;

    /// Generic scoring given a raw 0–1 confidence and factor context.
    ConfidenceScore score(float rawConfidence,
                          const ConfidenceFactors &factors) const;

    // -----------------------------------------------------------------------
    // Threshold configuration
    // -----------------------------------------------------------------------

    /// Score threshold for High confidence (default 0.70).
    void setHighThreshold(float t) { highThreshold_ = t; }

    /// Score threshold for Medium confidence (default 0.40).
    void setMediumThreshold(float t) { mediumThreshold_ = t; }

    // -----------------------------------------------------------------------
    // Static utilities
    // -----------------------------------------------------------------------

    static ConfidenceLevel levelFromScore(float score,
                                          float highThresh = 0.70f,
                                          float medThresh = 0.40f);

    static std::string levelToString(ConfidenceLevel l);
    static std::string colorForLevel(ConfidenceLevel l);

  private:
    float highThreshold_ = 0.70f;
    float mediumThreshold_ = 0.40f;

    /// Weighted geometric mean of the individual factor scores.
    float computeComposite(float rawConfidence,
                           const ConfidenceFactors &f) const;

    static std::string buildDescription(float score, ConfidenceLevel level,
                                        const ConfidenceFactors &f);
  };

} // namespace samvad::analysis

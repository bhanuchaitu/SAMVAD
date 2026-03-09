// ============================================================================
// StructuralAnalyzer.h — SAMVAD Phase 3.1
// Novelty-based segmentation of a piece into structural sections
// (Intro, Verse, Chorus, Bridge, Outro, etc.) based on the chord timeline.
// ============================================================================
#pragma once

#include <string>
#include <vector>
#include "samvad/analysis/MidiFileAnalyzer.h"

namespace samvad::analysis
{

  /// Coarse structural section labels.
  enum class SegmentLabel
  {
    Intro,
    A,      ///< primary theme
    APrime, ///< variation of A
    B,      ///< contrasting section
    BPrime,
    Bridge,
    Chorus,
    Verse,
    Outro,
    Unknown
  };

  struct StructuralSegment
  {
    double startSec;
    double endSec;
    SegmentLabel label;
    std::string labelStr;
    float energyMean;   ///< mean pitch energy of this section
    float noveltyScore; ///< how different from the previous section
  };

  struct StructuralAnalysisResult
  {
    std::vector<StructuralSegment> segments;

    /// Compact form string, e.g. "A A B A" or "Intro Verse Chorus Verse Outro".
    std::string form;

    double dominantSegmentDurationSec = 0.0;
    int sectionCount = 0;
  };

  // ============================================================================
  // StructuralAnalyzer
  // ============================================================================

  class StructuralAnalyzer
  {
  public:
    StructuralAnalyzer() = default;

    /// Derive structural sections from a timed chord timeline.
    StructuralAnalysisResult analyze(
        const std::vector<TimedChordResult> &chordTimeline,
        double totalDurationSec);

    /// Width of each analysis frame when computing the novelty function
    /// (seconds, default 4.0).
    void setAnalysisWindowSec(double s) { analysisWindowSec_ = s; }

    /// Segment boundaries closer than this are merged (seconds, default 4.0).
    void setMinSegmentSec(double s) { minSegmentSec_ = s; }

    /// Novelty-peak threshold as a fraction of the maximum peak (default 0.35).
    void setNoveltyThreshold(float t) { noveltyThreshold_ = t; }

    static std::string labelToString(SegmentLabel l);

  private:
    double analysisWindowSec_ = 4.0;
    double minSegmentSec_ = 4.0;
    float noveltyThreshold_ = 0.35f;

    /// 12-bin pitch-class energy vector aggregated over [startSec, endSec].
    std::vector<float> computeChroma(
        const std::vector<TimedChordResult> &chords,
        double startSec, double endSec) const;

    /// L2-normalised cosine distance between two chroma vectors.
    float chromaDistance(const std::vector<float> &a,
                         const std::vector<float> &b) const;

    /// Compute the self-distance novelty curve across the timeline.
    std::vector<std::pair<double, float>> noveltyFunction(
        const std::vector<TimedChordResult> &chords,
        double totalDurationSec) const;

    /// Assign a human-readable label to each detected boundary.
    SegmentLabel assignLabel(int idx, float novelty, float energy,
                             bool similarToPrevious) const;
  };

} // namespace samvad::analysis

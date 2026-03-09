// ============================================================================
// TempoAnalyzer.h — SAMVAD Phase 3.1
// Derives BPM statistics and beat grids from MIDI tempo events.
// Works on data already extracted by MidiFileAnalyzer.
// ============================================================================
#pragma once

#include <string>
#include <vector>
#include "samvad/analysis/MidiFileAnalyzer.h"

namespace samvad::analysis
{

  /// Broad characterisation of how tempo behaves in a piece.
  enum class TempoStyle
  {
    Stable,      ///< BPM variance < 5 %
    Rubato,      ///< large erratic swings
    Accelerando, ///< consistently increasing BPM
    Ritardando,  ///< consistently decreasing BPM
    Mixed        ///< combination / alternating
  };

  struct TempoAnalysisResult
  {
    double medianBpm = 120.0;
    double minBpm = 120.0;
    double maxBpm = 120.0;
    double bpmVariancePercent = 0.0;

    TempoStyle style;
    std::string styleDescription;

    std::vector<TempoEvent> tempoEvents;
    std::vector<BeatMarker> beats;
    std::vector<double> beatIntervalsSec; ///< raw inter-beat intervals
  };

  // ============================================================================
  // TempoAnalyzer
  // ============================================================================

  class TempoAnalyzer
  {
  public:
    TempoAnalyzer() = default;

    /// Analyze tempo statistics from a prepared tempo map and beat grid.
    TempoAnalysisResult analyze(const std::vector<TempoEvent> &tempoMap,
                                const std::vector<BeatMarker> &beats,
                                double totalDurationSec);

    // -----------------------------------------------------------------------
    // Utilities
    // -----------------------------------------------------------------------

    /// Build a uniform beat grid from a constant BPM and time signature.
    static std::vector<BeatMarker> buildUniformGrid(
        double bpm, int beatsPerBar, double durationSec);

    /// Build a beat grid that respects tempo-change events.
    static std::vector<BeatMarker> buildGridFromTempoMap(
        const std::vector<TempoEvent> &tempoMap,
        int beatsPerBar,
        double durationSec);

    /// Classify the tempo style from a BPM series.
    static TempoStyle detectStyle(const std::vector<double> &bpmSeries);

    static std::string styleToString(TempoStyle s);
  };

} // namespace samvad::analysis

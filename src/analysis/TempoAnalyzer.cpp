// ============================================================================
// TempoAnalyzer.cpp — SAMVAD Phase 3.1
// ============================================================================
#include "samvad/analysis/TempoAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <sstream>

namespace samvad::analysis
{

  // ============================================================================
  // analyze
  // ============================================================================
  TempoAnalysisResult TempoAnalyzer::analyze(
      const std::vector<TempoEvent> &tempoMap,
      const std::vector<BeatMarker> &beats,
      double /*totalDurationSec*/)
  {
    TempoAnalysisResult res;
    res.tempoEvents = tempoMap;
    res.beats = beats;

    if (tempoMap.empty())
    {
      res.medianBpm = 120.0;
      res.minBpm = 120.0;
      res.maxBpm = 120.0;
      res.bpmVariancePercent = 0.0;
      res.style = TempoStyle::Stable;
      res.styleDescription = "Constant 120 BPM (no tempo events)";
      return res;
    }

    // Build BPM series (one entry per tempo event)
    std::vector<double> bpmSeries;
    bpmSeries.reserve(tempoMap.size());
    for (const auto &te : tempoMap)
      bpmSeries.push_back(te.bpm);

    // --- Statistics -------------------------------------------------------
    auto sorted = bpmSeries;
    std::sort(sorted.begin(), sorted.end());

    res.minBpm = sorted.front();
    res.maxBpm = sorted.back();

    size_t mid = sorted.size() / 2;
    res.medianBpm = (sorted.size() % 2 == 0)
                        ? (sorted[mid - 1] + sorted[mid]) / 2.0
                        : sorted[mid];

    double mean = std::accumulate(bpmSeries.begin(), bpmSeries.end(), 0.0) / static_cast<double>(bpmSeries.size());

    double variance = 0.0;
    for (double b : bpmSeries)
      variance += (b - mean) * (b - mean);
    variance /= static_cast<double>(bpmSeries.size());

    res.bpmVariancePercent = (mean > 0.0)
                                 ? std::sqrt(variance) / mean * 100.0
                                 : 0.0;

    // --- Beat intervals ---------------------------------------------------
    for (size_t i = 1; i < beats.size(); ++i)
      res.beatIntervalsSec.push_back(beats[i].timeSec - beats[i - 1].timeSec);

    // --- Style classification --------------------------------------------
    res.style = detectStyle(bpmSeries);
    res.styleDescription = styleToString(res.style);

    // Append variance detail
    std::ostringstream oss;
    oss << res.styleDescription
        << " (BPM variance " << static_cast<int>(res.bpmVariancePercent) << "%)";
    res.styleDescription = oss.str();

    return res;
  }

  // ============================================================================
  // buildUniformGrid
  // ============================================================================
  std::vector<BeatMarker>
  TempoAnalyzer::buildUniformGrid(double bpm, int beatsPerBar,
                                  double durationSec)
  {
    std::vector<BeatMarker> grid;
    if (bpm <= 0.0 || beatsPerBar <= 0 || durationSec <= 0.0)
      return grid;

    double beatSec = 60.0 / bpm;
    int bar = 0;
    int beat = 0;

    for (double t = 0.0; t < durationSec; t += beatSec)
    {
      grid.push_back({t, beat, bar});
      if (++beat >= beatsPerBar)
      {
        beat = 0;
        ++bar;
      }
    }
    return grid;
  }

  // ============================================================================
  // buildGridFromTempoMap
  // ============================================================================
  std::vector<BeatMarker>
  TempoAnalyzer::buildGridFromTempoMap(const std::vector<TempoEvent> &tempoMap,
                                       int beatsPerBar,
                                       double durationSec)
  {
    std::vector<BeatMarker> grid;
    if (tempoMap.empty() || durationSec <= 0.0)
      return grid;

    int bar = 0;
    int beat = 0;
    size_t seg = 0; // current tempo segment index
    double t = 0.0;

    while (t < durationSec)
    {
      // Advance segment pointer
      while (seg + 1 < tempoMap.size() && tempoMap[seg + 1].timeSec <= t)
        ++seg;

      double bpm = tempoMap[seg].bpm;
      double beatSec = 60.0 / std::max(bpm, 1.0);

      grid.push_back({t, beat, bar});
      if (++beat >= beatsPerBar)
      {
        beat = 0;
        ++bar;
      }

      t += beatSec;
    }
    return grid;
  }

  // ============================================================================
  // detectStyle
  // ============================================================================
  TempoStyle TempoAnalyzer::detectStyle(const std::vector<double> &bpmSeries)
  {
    if (bpmSeries.size() < 2)
      return TempoStyle::Stable;

    // Coefficient of variation
    double sum = 0.0;
    for (double b : bpmSeries)
      sum += b;
    double mean = sum / bpmSeries.size();

    double var = 0.0;
    for (double b : bpmSeries)
      var += (b - mean) * (b - mean);
    double cv = std::sqrt(var / bpmSeries.size()) / std::max(mean, 1.0);

    if (cv < 0.05)
      return TempoStyle::Stable;

    // Trend detection via linear slope
    // Use simple first-vs-last comparison over quartiles
    size_t q1 = bpmSeries.size() / 4;
    size_t q3 = 3 * bpmSeries.size() / 4;

    double earlyAvg = 0.0, lateAvg = 0.0;
    int cnt = 0;

    for (size_t i = 0; i <= q1; ++i)
    {
      earlyAvg += bpmSeries[i];
      ++cnt;
    }
    earlyAvg /= cnt;
    cnt = 0;
    for (size_t i = q3; i < bpmSeries.size(); ++i)
    {
      lateAvg += bpmSeries[i];
      ++cnt;
    }
    lateAvg /= cnt;

    double trendFrac = std::abs(lateAvg - earlyAvg) / std::max(earlyAvg, 1.0);

    if (trendFrac > 0.08)
      return (lateAvg > earlyAvg) ? TempoStyle::Accelerando : TempoStyle::Ritardando;

    if (cv < 0.20)
      return TempoStyle::Rubato;
    return TempoStyle::Mixed;
  }

  // ============================================================================
  // styleToString
  // ============================================================================
  std::string TempoAnalyzer::styleToString(TempoStyle s)
  {
    switch (s)
    {
    case TempoStyle::Stable:
      return "Stable";
    case TempoStyle::Rubato:
      return "Rubato";
    case TempoStyle::Accelerando:
      return "Accelerando";
    case TempoStyle::Ritardando:
      return "Ritardando";
    case TempoStyle::Mixed:
      return "Mixed";
    }
    return "Unknown";
  }

} // namespace samvad::analysis

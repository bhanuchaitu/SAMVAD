// ============================================================================
// StructuralAnalyzer.cpp — SAMVAD Phase 3.1
// ============================================================================
#include "samvad/analysis/StructuralAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <sstream>

namespace samvad::analysis
{

  // ============================================================================
  // Helpers
  // ============================================================================
  namespace
  {
    /// Map a MIDI root note (0–11) to its 12-chroma-bin energy.
    /// Adds the chord's confidence to its root and closely related bins.
    void addChordToChroma(std::vector<float> &chroma, int root, float conf)
    {
      if (root < 0 || root > 11)
        return;
      chroma[static_cast<size_t>(root)] += conf;
      chroma[static_cast<size_t>((root + 7) % 12)] += conf * 0.5f;
      chroma[static_cast<size_t>((root + 5) % 12)] += conf * 0.4f;
      chroma[static_cast<size_t>((root + 4) % 12)] += conf * 0.3f;
    }
  } // namespace

  // ============================================================================
  // computeChroma
  // ============================================================================
  std::vector<float>
  StructuralAnalyzer::computeChroma(
      const std::vector<TimedChordResult> &chords,
      double startSec, double endSec) const
  {
    std::vector<float> chroma(12, 0.0f);

    for (const auto &tc : chords)
    {
      // Include chord if its window overlaps [startSec, endSec)
      if (tc.endSec <= startSec || tc.startSec >= endSec)
        continue;

      double overlap = std::min(tc.endSec, endSec) - std::max(tc.startSec, startSec);
      float weight = static_cast<float>(overlap / (endSec - startSec));

      addChordToChroma(chroma, static_cast<int>(tc.chord.root), tc.confidence * weight);
    }

    // L2-normalise
    float norm = 0.0f;
    for (float v : chroma)
      norm += v * v;
    norm = std::sqrt(norm);
    if (norm > 0.0f)
      for (float &v : chroma)
        v /= norm;

    return chroma;
  }

  // ============================================================================
  // chromaDistance
  // ============================================================================
  float StructuralAnalyzer::chromaDistance(const std::vector<float> &a,
                                           const std::vector<float> &b) const
  {
    // Cosine distance: 1 - dot(a, b) (already L2-normalised)
    float dot = 0.0f;
    for (size_t i = 0; i < std::min(a.size(), b.size()); ++i)
      dot += a[i] * b[i];
    return 1.0f - std::clamp(dot, -1.0f, 1.0f);
  }

  // ============================================================================
  // noveltyFunction
  // ============================================================================
  std::vector<std::pair<double, float>>
  StructuralAnalyzer::noveltyFunction(
      const std::vector<TimedChordResult> &chords,
      double totalDurationSec) const
  {
    std::vector<std::pair<double, float>> curve;
    if (totalDurationSec <= 0.0 || chords.empty())
      return curve;

    const double step = analysisWindowSec_ / 2.0; // 50 % overlap

    std::vector<float> prevChroma;

    for (double t = 0.0; t < totalDurationSec - analysisWindowSec_; t += step)
    {
      auto cur = computeChroma(chords, t, t + analysisWindowSec_);

      if (!prevChroma.empty())
      {
        float d = chromaDistance(prevChroma, cur);
        curve.emplace_back(t + analysisWindowSec_ / 2.0, d);
      }
      prevChroma = cur;
    }
    return curve;
  }

  // ============================================================================
  // assignLabel
  // ============================================================================
  SegmentLabel StructuralAnalyzer::assignLabel(int idx, float /*novelty*/,
                                               float energy, bool similarToPrev) const
  {
    if (idx == 0)
      return SegmentLabel::Intro;

    if (similarToPrev)
      return SegmentLabel::APrime;
    if (energy < 0.15f)
      return SegmentLabel::Bridge;

    // Alternate A/B based on index
    return (idx % 2 == 0) ? SegmentLabel::A : SegmentLabel::B;
  }

  // ============================================================================
  // labelToString
  // ============================================================================
  std::string StructuralAnalyzer::labelToString(SegmentLabel l)
  {
    switch (l)
    {
    case SegmentLabel::Intro:
      return "Intro";
    case SegmentLabel::A:
      return "A";
    case SegmentLabel::APrime:
      return "A'";
    case SegmentLabel::B:
      return "B";
    case SegmentLabel::BPrime:
      return "B'";
    case SegmentLabel::Bridge:
      return "Bridge";
    case SegmentLabel::Chorus:
      return "Chorus";
    case SegmentLabel::Verse:
      return "Verse";
    case SegmentLabel::Outro:
      return "Outro";
    case SegmentLabel::Unknown:
      return "?";
    }
    return "?";
  }

  // ============================================================================
  // analyze
  // ============================================================================
  StructuralAnalysisResult
  StructuralAnalyzer::analyze(
      const std::vector<TimedChordResult> &chordTimeline,
      double totalDurationSec)
  {
    StructuralAnalysisResult res;
    if (chordTimeline.empty() || totalDurationSec <= 0.0)
      return res;

    // -----------------------------------------------------------------------
    // 1. Build novelty curve
    // -----------------------------------------------------------------------
    auto curve = noveltyFunction(chordTimeline, totalDurationSec);
    if (curve.empty())
    {
      // Treat whole piece as one segment
      StructuralSegment seg;
      seg.startSec = 0.0;
      seg.endSec = totalDurationSec;
      seg.label = SegmentLabel::A;
      seg.labelStr = "A";
      seg.energyMean = 0.5f;
      seg.noveltyScore = 0.0f;
      res.segments.push_back(seg);
      res.form = "A";
      return res;
    }

    // -----------------------------------------------------------------------
    // 2. Find peaks in novelty curve → section boundaries
    // -----------------------------------------------------------------------
    float maxNovelty = 0.0f;
    for (const auto &[t, n] : curve)
      maxNovelty = std::max(maxNovelty, n);
    float threshold = maxNovelty * noveltyThreshold_;

    std::vector<double> boundaries;
    boundaries.push_back(0.0);

    for (size_t i = 1; i + 1 < curve.size(); ++i)
    {
      auto [t, n] = curve[i];
      // Local peak
      if (n >= threshold && n >= curve[i - 1].second && n >= curve[i + 1].second)
      {
        // Merge with previous boundary if too close
        if (t - boundaries.back() >= minSegmentSec_)
          boundaries.push_back(t);
      }
    }
    boundaries.push_back(totalDurationSec);

    // -----------------------------------------------------------------------
    // 3. Build segment list
    // -----------------------------------------------------------------------
    std::vector<float> prevChroma;
    int idx = 0;

    for (size_t i = 0; i + 1 < boundaries.size(); ++i)
    {
      double start = boundaries[i];
      double end = boundaries[i + 1];

      if (end - start < minSegmentSec_ * 0.5)
        continue;

      // Energy mean
      float energy = 0.0f;
      int cnt = 0;
      for (const auto &tc : chordTimeline)
      {
        if (tc.endSec > start && tc.startSec < end)
        {
          energy += tc.confidence;
          ++cnt;
        }
      }
      if (cnt > 0)
        energy /= cnt;

      // Novelty at boundary
      float novelty = 0.0f;
      for (const auto &[t, n] : curve)
        if (std::abs(t - start) < analysisWindowSec_)
          novelty = std::max(novelty, n);

      // Similarity to previous segment
      auto curChroma = computeChroma(chordTimeline, start, end);
      bool similar = !prevChroma.empty() && chromaDistance(prevChroma, curChroma) < 0.3f;
      prevChroma = curChroma;

      SegmentLabel lbl = assignLabel(idx, novelty, energy, similar);

      // Outro: last segment
      if (i + 2 == boundaries.size())
        lbl = SegmentLabel::Outro;

      StructuralSegment seg;
      seg.startSec = start;
      seg.endSec = end;
      seg.label = lbl;
      seg.labelStr = labelToString(lbl);
      seg.energyMean = energy;
      seg.noveltyScore = novelty;
      res.segments.push_back(seg);

      ++idx;
    }

    res.sectionCount = static_cast<int>(res.segments.size());

    // -----------------------------------------------------------------------
    // 4. Build form string
    // -----------------------------------------------------------------------
    std::ostringstream oss;
    for (size_t i = 0; i < res.segments.size(); ++i)
    {
      if (i > 0)
        oss << ' ';
      oss << res.segments[i].labelStr;
    }
    res.form = oss.str();

    // -----------------------------------------------------------------------
    // 5. Dominant segment duration
    // -----------------------------------------------------------------------
    if (!res.segments.empty())
    {
      double maxDur = 0.0;
      for (const auto &s : res.segments)
        maxDur = std::max(maxDur, s.endSec - s.startSec);
      res.dominantSegmentDurationSec = maxDur;
    }

    return res;
  }

} // namespace samvad::analysis

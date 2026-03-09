// ============================================================================
// ConfidenceScorer.cpp — SAMVAD Phase 3.4
// ============================================================================
#include "samvad/analysis/ConfidenceScorer.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace samvad::analysis
{

  // ============================================================================
  // Static helpers
  // ============================================================================

  ConfidenceLevel ConfidenceScorer::levelFromScore(float score,
                                                   float highThresh,
                                                   float medThresh)
  {
    if (score >= highThresh)
      return ConfidenceLevel::High;
    if (score >= medThresh)
      return ConfidenceLevel::Medium;
    return ConfidenceLevel::Low;
  }

  std::string ConfidenceScorer::levelToString(ConfidenceLevel l)
  {
    switch (l)
    {
    case ConfidenceLevel::High:
      return "High";
    case ConfidenceLevel::Medium:
      return "Medium";
    case ConfidenceLevel::Low:
      return "Low";
    }
    return "Unknown";
  }

  std::string ConfidenceScorer::colorForLevel(ConfidenceLevel l)
  {
    switch (l)
    {
    case ConfidenceLevel::High:
      return "#4CAF50"; // green
    case ConfidenceLevel::Medium:
      return "#FF9800"; // amber
    case ConfidenceLevel::Low:
      return "#F44336"; // red
    }
    return "#9E9E9E";
  }

  // ============================================================================
  // computeComposite
  // ============================================================================
  float ConfidenceScorer::computeComposite(float rawConfidence,
                                           const ConfidenceFactors &f) const
  {
    // Weighted product of all factors (log-domain sum for numerical stability)
    // Each factor is clamped to [0.01, 1.0] to avoid log(0)
    auto safe = [](float v)
    {
      return std::max(0.01f, std::min(1.0f, v));
    };

    float base = safe(rawConfidence);

    // Factor weights (relative importance)
    float weighted =
        std::pow(base, 3.0f) * // raw confidence is most important
        std::pow(safe(f.beatAlignmentScore), 1.5f) *
        std::pow(safe(f.harmonicFitScore), 1.5f) *
        std::pow(safe(f.algorithmConsensus), 1.0f) *
        std::pow(safe(f.durationWeight), 0.5f) *
        std::pow(safe(f.velocityWeight), 0.5f);

    // Normalise by the denominator exponent total (sum = 3+1.5+1.5+1+0.5+0.5 = 8)
    float composite = std::pow(weighted, 1.0f / 8.0f);

    return std::clamp(composite, 0.0f, 1.0f);
  }

  // ============================================================================
  // buildDescription
  // ============================================================================
  std::string ConfidenceScorer::buildDescription(float score,
                                                 ConfidenceLevel level,
                                                 const ConfidenceFactors &f)
  {
    std::ostringstream oss;
    oss << levelToString(level) << " confidence";

    if (f.beatAlignmentScore < 0.6f)
      oss << " — weak beat alignment";
    else if (f.harmonicFitScore < 0.5f)
      oss << " — poor harmonic fit";
    else if (f.algorithmConsensus < 0.5f)
      oss << " — detectors disagree";
    else if (score >= 0.85f)
      oss << " — strong beat, clear tonality";

    return oss.str();
  }

  // ============================================================================
  // score (generic)
  // ============================================================================
  ConfidenceScore ConfidenceScorer::score(float rawConfidence,
                                          const ConfidenceFactors &factors) const
  {
    float composite = computeComposite(rawConfidence, factors);
    auto level = levelFromScore(composite, highThreshold_, mediumThreshold_);

    ConfidenceScore cs;
    cs.score = composite;
    cs.level = level;
    cs.colorHex = colorForLevel(level);
    cs.description = buildDescription(composite, level, factors);
    cs.factors = factors;
    return cs;
  }

  // ============================================================================
  // scoreChord
  // ============================================================================
  ConfidenceScore ConfidenceScorer::scoreChord(
      const Chord &chord,
      const ConfidenceFactors &factors) const
  {
    return score(chord.confidence, factors);
  }

  // ============================================================================
  // scoreRaga
  // ============================================================================
  ConfidenceScore ConfidenceScorer::scoreRaga(
      const RagaDetectionResult &raga,
      const ConfidenceFactors &factors) const
  {
    float rawConf = raga.candidates.empty()
                        ? 0.0f
                        : raga.candidates[0].confidence;
    return score(rawConf, factors);
  }

} // namespace samvad::analysis

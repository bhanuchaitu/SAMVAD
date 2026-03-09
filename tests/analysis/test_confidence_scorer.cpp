// ============================================================================
// test_confidence_scorer.cpp — Phase 3.4 tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "samvad/analysis/ConfidenceScorer.h"

using namespace samvad::analysis;
using namespace samvad;

// ===========================================================================
// levelFromScore
// ===========================================================================
TEST_CASE("levelFromScore: high threshold", "[confidence]")
{
  CHECK(ConfidenceScorer::levelFromScore(0.90f) == ConfidenceLevel::High);
  CHECK(ConfidenceScorer::levelFromScore(0.70f) == ConfidenceLevel::High);
}

TEST_CASE("levelFromScore: medium threshold", "[confidence]")
{
  CHECK(ConfidenceScorer::levelFromScore(0.50f) == ConfidenceLevel::Medium);
  CHECK(ConfidenceScorer::levelFromScore(0.40f) == ConfidenceLevel::Medium);
}

TEST_CASE("levelFromScore: low threshold", "[confidence]")
{
  CHECK(ConfidenceScorer::levelFromScore(0.39f) == ConfidenceLevel::Low);
  CHECK(ConfidenceScorer::levelFromScore(0.00f) == ConfidenceLevel::Low);
}

// ===========================================================================
// colorForLevel
// ===========================================================================
TEST_CASE("colorForLevel returns correct hex codes", "[confidence]")
{
  CHECK(ConfidenceScorer::colorForLevel(ConfidenceLevel::High) == "#4CAF50");
  CHECK(ConfidenceScorer::colorForLevel(ConfidenceLevel::Medium) == "#FF9800");
  CHECK(ConfidenceScorer::colorForLevel(ConfidenceLevel::Low) == "#F44336");
}

// ===========================================================================
// levelToString
// ===========================================================================
TEST_CASE("levelToString returns non-empty strings", "[confidence]")
{
  CHECK_FALSE(ConfidenceScorer::levelToString(ConfidenceLevel::High).empty());
  CHECK_FALSE(ConfidenceScorer::levelToString(ConfidenceLevel::Medium).empty());
  CHECK_FALSE(ConfidenceScorer::levelToString(ConfidenceLevel::Low).empty());
}

// ===========================================================================
// score() — generic path
// ===========================================================================
TEST_CASE("Perfect factors yield score near 1.0", "[confidence]")
{
  ConfidenceScorer cs;
  ConfidenceFactors perfect{1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
  auto s = cs.score(1.0f, perfect);
  CHECK(s.score == Catch::Approx(1.0f).margin(0.01f));
  CHECK(s.level == ConfidenceLevel::High);
  CHECK(s.colorHex == "#4CAF50");
}

TEST_CASE("Zero raw confidence yields Low level", "[confidence]")
{
  ConfidenceScorer cs;
  ConfidenceFactors perfect{1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
  auto s = cs.score(0.0f, perfect);
  CHECK(s.level == ConfidenceLevel::Low);
}

TEST_CASE("Beat alignment = 0 drags composite score down", "[confidence]")
{
  ConfidenceScorer cs;
  ConfidenceFactors weakBeat{1.0f, 0.0f, 1.0f, 1.0f, 1.0f}; // beatAlignment=0
  auto highBeat = cs.score(0.9f, {1.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  auto lowBeat = cs.score(0.9f, weakBeat);
  CHECK(lowBeat.score < highBeat.score);
}

TEST_CASE("Algorithm consensus below 0.5 reduces to at most Medium", "[confidence]")
{
  ConfidenceScorer cs;
  ConfidenceFactors noConsensus{1.0f, 1.0f, 1.0f, 0.0f, 1.0f};
  auto s = cs.score(0.95f, noConsensus);
  // With zero consensus the composite should not be High
  // (may be Medium or Low depending on the weighting formula)
  CHECK(s.level != ConfidenceLevel::High);
}

// ===========================================================================
// scoreChord
// ===========================================================================
TEST_CASE("scoreChord: wraps Chord.confidence correctly", "[confidence]")
{
  Chord chord;
  chord.confidence = 0.85f;

  ConfidenceScorer cs;
  ConfidenceFactors f{1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
  auto s = cs.scoreChord(chord, f);
  CHECK(s.score > 0.0f);
  CHECK(s.score <= 1.0f);
}

// ===========================================================================
// scoreRaga
// ===========================================================================
TEST_CASE("scoreRaga: empty candidates gives score 0", "[confidence]")
{
  RagaDetectionResult raga;
  // candidates is empty by default

  ConfidenceScorer cs;
  ConfidenceFactors f{1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
  auto s = cs.scoreRaga(raga, f);
  CHECK(s.level == ConfidenceLevel::Low);
}

TEST_CASE("scoreRaga: high-confidence candidate maps to High", "[confidence]")
{
  RagaDetectionResult raga;
  RagaCandidate c;
  c.confidence = 0.95f;
  raga.candidates.push_back(c);

  ConfidenceScorer cs;
  ConfidenceFactors f{1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
  auto s = cs.scoreRaga(raga, f);
  CHECK(s.level == ConfidenceLevel::High);
}

// ===========================================================================
// Custom thresholds
// ===========================================================================
TEST_CASE("Custom high threshold changes classification", "[confidence]")
{
  ConfidenceScorer cs;
  cs.setHighThreshold(0.95f); // stricter

  ConfidenceFactors perfect{1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
  auto s = cs.score(0.80f, perfect);
  // 0.80 < 0.95 → should NOT be High
  CHECK(s.level != ConfidenceLevel::High);
}

TEST_CASE("Description string is non-empty", "[confidence]")
{
  ConfidenceScorer cs;
  ConfidenceFactors f{0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
  auto s = cs.score(0.5f, f);
  CHECK_FALSE(s.description.empty());
}

// ============================================================================
// test_structural_analyzer.cpp — Phase 3 tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "samvad/analysis/StructuralAnalyzer.h"
#include "samvad/analysis/MidiFileAnalyzer.h"

using namespace samvad::analysis;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

/// Build a synthetic chord timeline with uniform windows.
static std::vector<TimedChordResult>
makeTimeline(double totalSec, double windowSec, int root, float conf = 0.85f)
{
  std::vector<TimedChordResult> tl;
  for (double t = 0.0; t < totalSec; t += windowSec)
  {
    TimedChordResult tcr;
    tcr.startSec = t;
    tcr.endSec = t + windowSec;
    tcr.confidence = conf;
    tcr.chord.root = static_cast<samvad::PitchClass>(root);
    tl.push_back(tcr);
  }
  return tl;
}

/// Build a two-section timeline: root1 for first half, root2 for second.
static std::vector<TimedChordResult>
makeTwoSectionTimeline(double totalSec, int root1, int root2)
{
  auto part1 = makeTimeline(totalSec / 2.0, 0.5, root1);
  auto part2 = makeTimeline(totalSec / 2.0, 0.5, root2);
  for (auto &tc : part2)
  {
    tc.startSec += totalSec / 2.0;
    tc.endSec += totalSec / 2.0;
  }
  part1.insert(part1.end(), part2.begin(), part2.end());
  return part1;
}

// ===========================================================================
// labelToString
// ===========================================================================
TEST_CASE("labelToString: all labels produce non-empty strings", "[structural]")
{
  CHECK_FALSE(StructuralAnalyzer::labelToString(SegmentLabel::Intro).empty());
  CHECK_FALSE(StructuralAnalyzer::labelToString(SegmentLabel::A).empty());
  CHECK_FALSE(StructuralAnalyzer::labelToString(SegmentLabel::APrime).empty());
  CHECK_FALSE(StructuralAnalyzer::labelToString(SegmentLabel::B).empty());
  CHECK_FALSE(StructuralAnalyzer::labelToString(SegmentLabel::Bridge).empty());
  CHECK_FALSE(StructuralAnalyzer::labelToString(SegmentLabel::Outro).empty());
  CHECK_FALSE(StructuralAnalyzer::labelToString(SegmentLabel::Unknown).empty());
}

// ===========================================================================
// analyze — degenerate cases
// ===========================================================================
TEST_CASE("analyze: empty timeline returns empty result", "[structural]")
{
  StructuralAnalyzer sa;
  auto res = sa.analyze({}, 0.0);
  CHECK(res.segments.empty());
}

TEST_CASE("analyze: single-chord piece = one segment", "[structural]")
{
  StructuralAnalyzer sa;
  sa.setMinSegmentSec(1.0);
  sa.setAnalysisWindowSec(0.5);

  // 2-second piece, one chord root
  auto tl = makeTimeline(2.0, 0.5, 0 /* C */, 0.9f);

  auto res = sa.analyze(tl, 2.0);
  CHECK(res.sectionCount >= 1);
}

// ===========================================================================
// analyze — two contrasting sections
// ===========================================================================
TEST_CASE("analyze: two contrasting halves produces >= 2 segments", "[structural]")
{
  StructuralAnalyzer sa;
  sa.setMinSegmentSec(4.0);
  sa.setAnalysisWindowSec(4.0);
  sa.setNoveltyThreshold(0.1f);

  // 32-second piece: C major for first 16 s, then F# major
  auto tl = makeTwoSectionTimeline(32.0, 0 /* C */, 6 /* F# */);

  auto res = sa.analyze(tl, 32.0);
  CHECK(res.sectionCount >= 2);
}

TEST_CASE("analyze: form string is non-empty", "[structural]")
{
  StructuralAnalyzer sa;
  sa.setMinSegmentSec(2.0);
  sa.setAnalysisWindowSec(2.0);

  auto tl = makeTimeline(8.0, 0.5, 0, 0.8f);
  auto res = sa.analyze(tl, 8.0);
  CHECK_FALSE(res.form.empty());
}

// ===========================================================================
// analyze — segment coverage
// ===========================================================================
TEST_CASE("analyze: segments cover full duration", "[structural]")
{
  StructuralAnalyzer sa;
  sa.setMinSegmentSec(2.0);
  sa.setAnalysisWindowSec(2.0);

  auto tl = makeTimeline(20.0, 0.5, 0, 0.8f);
  auto res = sa.analyze(tl, 20.0);

  REQUIRE_FALSE(res.segments.empty());

  // First segment starts at 0
  CHECK(res.segments.front().startSec == Catch::Approx(0.0).margin(0.5));

  // Last segment ends near totalDurationSec
  CHECK(res.segments.back().endSec >= 19.0);
}

// ===========================================================================
// analyze — segment energies are non-negative
// ===========================================================================
TEST_CASE("analyze: all segment energies are non-negative", "[structural]")
{
  StructuralAnalyzer sa;
  sa.setMinSegmentSec(2.0);
  sa.setAnalysisWindowSec(2.0);

  auto tl = makeTimeline(16.0, 0.5, 5, 0.7f);
  auto res = sa.analyze(tl, 16.0);

  for (const auto &seg : res.segments)
    CHECK(seg.energyMean >= 0.0f);
}

// ===========================================================================
// StructuralAnalysisResult defaults
// ===========================================================================
TEST_CASE("StructuralAnalysisResult: default construction", "[structural]")
{
  StructuralAnalysisResult r;
  CHECK(r.segments.empty());
  CHECK(r.sectionCount == 0);
  CHECK(r.dominantSegmentDurationSec == Catch::Approx(0.0));
}

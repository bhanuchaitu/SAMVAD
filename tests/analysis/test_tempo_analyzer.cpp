// ============================================================================
// test_tempo_analyzer.cpp — Phase 3 tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "samvad/analysis/TempoAnalyzer.h"

using namespace samvad::analysis;

// ===========================================================================
// buildUniformGrid
// ===========================================================================
TEST_CASE("buildUniformGrid: 120 BPM 4/4 for 4 seconds = 8 beats", "[tempo]")
{
  auto grid = TempoAnalyzer::buildUniformGrid(120.0, 4, 4.0);
  // 120 BPM → 0.5 s/beat → 8 beats in 4 s
  CHECK(grid.size() == 8);
}

TEST_CASE("buildUniformGrid: bar indices increment every 4 beats", "[tempo]")
{
  auto grid = TempoAnalyzer::buildUniformGrid(120.0, 4, 8.0);
  // Beat grid: beat 0 bar 0, beat 1 bar 0, ... beat 4 bar 1
  REQUIRE(grid.size() >= 8);
  CHECK(grid[0].barIndex == 0);
  CHECK(grid[3].barIndex == 0);
  CHECK(grid[4].barIndex == 1);
}

TEST_CASE("buildUniformGrid: empty for zero duration", "[tempo]")
{
  auto grid = TempoAnalyzer::buildUniformGrid(120.0, 4, 0.0);
  CHECK(grid.empty());
}

TEST_CASE("buildUniformGrid: beat index resets at bar boundary", "[tempo]")
{
  auto grid = TempoAnalyzer::buildUniformGrid(60.0, 3, 9.0);
  // 60 BPM, 3/4 → beat every 1 s, bar every 3 s → 9 beats in 9 s
  REQUIRE(grid.size() == 9);
  CHECK(grid[0].beatIndexInBar == 0);
  CHECK(grid[1].beatIndexInBar == 1);
  CHECK(grid[2].beatIndexInBar == 2);
  CHECK(grid[3].beatIndexInBar == 0); // new bar
}

// ===========================================================================
// detectStyle
// ===========================================================================
TEST_CASE("detectStyle: constant BPM = Stable", "[tempo]")
{
  std::vector<double> bpms(10, 120.0);
  CHECK(TempoAnalyzer::detectStyle(bpms) == TempoStyle::Stable);
}

TEST_CASE("detectStyle: climbing BPM = Accelerando", "[tempo]")
{
  std::vector<double> bpms;
  for (int i = 0; i < 20; ++i)
    bpms.push_back(80.0 + i * 3.0);
  CHECK(TempoAnalyzer::detectStyle(bpms) == TempoStyle::Accelerando);
}

TEST_CASE("detectStyle: falling BPM = Ritardando", "[tempo]")
{
  std::vector<double> bpms;
  for (int i = 0; i < 20; ++i)
    bpms.push_back(150.0 - i * 3.0);
  CHECK(TempoAnalyzer::detectStyle(bpms) == TempoStyle::Ritardando);
}

TEST_CASE("detectStyle: single element = Stable", "[tempo]")
{
  CHECK(TempoAnalyzer::detectStyle({100.0}) == TempoStyle::Stable);
}

// ===========================================================================
// styleToString
// ===========================================================================
TEST_CASE("styleToString: all enum values non-empty", "[tempo]")
{
  CHECK_FALSE(TempoAnalyzer::styleToString(TempoStyle::Stable).empty());
  CHECK_FALSE(TempoAnalyzer::styleToString(TempoStyle::Rubato).empty());
  CHECK_FALSE(TempoAnalyzer::styleToString(TempoStyle::Accelerando).empty());
  CHECK_FALSE(TempoAnalyzer::styleToString(TempoStyle::Ritardando).empty());
  CHECK_FALSE(TempoAnalyzer::styleToString(TempoStyle::Mixed).empty());
}

// ===========================================================================
// analyze()
// ===========================================================================
TEST_CASE("analyze: single constant tempo, median = input BPM", "[tempo]")
{
  std::vector<TempoEvent> map = {{0.0, 100.0}};
  auto grid = TempoAnalyzer::buildUniformGrid(100.0, 4, 8.0);

  TempoAnalyzer ta;
  auto res = ta.analyze(map, grid, 8.0);

  CHECK(res.medianBpm == Catch::Approx(100.0));
  CHECK(res.minBpm == Catch::Approx(100.0));
  CHECK(res.maxBpm == Catch::Approx(100.0));
  CHECK(res.bpmVariancePercent == Catch::Approx(0.0).margin(0.1));
  CHECK(res.style == TempoStyle::Stable);
}

TEST_CASE("analyze: empty tempo map uses 120 BPM default", "[tempo]")
{
  TempoAnalyzer ta;
  auto res = ta.analyze({}, {}, 0.0);
  CHECK(res.medianBpm == Catch::Approx(120.0));
  CHECK(res.style == TempoStyle::Stable);
}

TEST_CASE("analyze: beat intervals are positive", "[tempo]")
{
  std::vector<TempoEvent> map = {{0.0, 120.0}};
  auto grid = TempoAnalyzer::buildUniformGrid(120.0, 4, 4.0);

  TempoAnalyzer ta;
  auto res = ta.analyze(map, grid, 4.0);

  for (double ioi : res.beatIntervalsSec)
    CHECK(ioi > 0.0);
}

// ===========================================================================
// buildGridFromTempoMap
// ===========================================================================
TEST_CASE("buildGridFromTempoMap: produces beats", "[tempo]")
{
  std::vector<TempoEvent> map = {{0.0, 120.0}};
  auto grid = TempoAnalyzer::buildGridFromTempoMap(map, 4, 4.0);
  CHECK_FALSE(grid.empty());
}

TEST_CASE("buildGridFromTempoMap: empty map = empty grid", "[tempo]")
{
  auto grid = TempoAnalyzer::buildGridFromTempoMap({}, 4, 4.0);
  CHECK(grid.empty());
}

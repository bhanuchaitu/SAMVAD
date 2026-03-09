// ============================================================================
// SAMVAD — HandSeparator Tests  (Phase 2)
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/core/HandSeparator.h"

using namespace samvad;

TEST_CASE("HandSeparator basic split at C4 (60)", "[core][hand]")
{
  HandSeparator hs(60);
  hs.setAdaptive(false);

  // Left hand: bass notes below C4; right hand: melody above
  std::vector<uint8_t> notes = {36, 43, 48, 60, 64, 67, 72};
  auto result = hs.separate(notes);

  SECTION("Left notes all < 60")
  {
    for (auto n : result.leftNotes)
      REQUIRE(n < 60);
  }

  SECTION("Right notes all >= 60")
  {
    for (auto n : result.rightNotes)
      REQUIRE(n >= 60);
  }
}

TEST_CASE("HandSeparator adaptive gap detection", "[core][hand]")
{
  HandSeparator hs;
  hs.setAdaptive(true);

  // Clear gap between bass chord (36-48) and melody (67-76)
  std::vector<uint8_t> notes = {36, 40, 43, 48, 67, 71, 74};
  auto result = hs.separate(notes);

  // All bass notes should be on the left
  REQUIRE(result.leftNotes.size() >= 3);
  REQUIRE(result.rightNotes.size() >= 2);
}

TEST_CASE("HandSeparator confidence", "[core][hand]")
{
  HandSeparator hs(60);
  hs.setAdaptive(false);

  // 12-semitone gap: full octave apart
  std::vector<uint8_t> notes = {48, 60};
  auto result = hs.separate(notes);

  // splitPoint is 60, so 48 goes left, 60 goes right
  REQUIRE(result.confidence > 0.5f);
}

TEST_CASE("HandSeparator empty input", "[core][hand]")
{
  HandSeparator hs;
  auto result = hs.separate({});
  REQUIRE(result.leftNotes.empty());
  REQUIRE(result.rightNotes.empty());
}

TEST_CASE("HandSeparator gapSplitPoint", "[core][hand]")
{
  // Sorted notes with a big gap between 48 and 67
  std::vector<uint8_t> sorted = {36, 40, 43, 48, 67, 71, 74};
  uint8_t split = HandSeparator::gapSplitPoint(sorted);

  // Gap is between 48 and 67, so split should be 49
  REQUIRE(split == 49);
}

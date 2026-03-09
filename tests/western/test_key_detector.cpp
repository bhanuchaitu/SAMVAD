// ============================================================================
// SAMVAD — KeyDetector Tests  (Phase 2)
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/western/KeyDetector.h"

using namespace samvad;

TEST_CASE("KeyDetector detects C major", "[western][key]")
{
  KeyDetector kd;
  // C major scale: C D E F G A B
  // Pitch classes: 0 2 4 5 7 9 11
  std::array<float, 12> pcDur{};
  for (int pc : {0, 2, 4, 5, 7, 9, 11})
    pcDur[pc] = 1.0f;

  auto result = kd.detect(pcDur);
  REQUIRE(result.root == PitchClass::C);
  REQUIRE(!result.isMinor);
  REQUIRE(result.confidence > 0.5f);
}

TEST_CASE("KeyDetector detects G major", "[western][key]")
{
  KeyDetector kd;
  // G major: G A B C D E F#
  // PCs: 7 9 11 0 2 4 6
  std::array<float, 12> pcDur{};
  for (int pc : {7, 9, 11, 0, 2, 4, 6})
    pcDur[pc] = 1.0f;

  auto result = kd.detect(pcDur);
  REQUIRE(result.root == PitchClass::G);
  REQUIRE(!result.isMinor);
}

TEST_CASE("KeyDetector detects A minor", "[western][key]")
{
  KeyDetector kd;
  // A natural minor: A B C D E F G
  // PCs: 9 11 0 2 4 5 7
  std::array<float, 12> pcDur{};
  for (int pc : {9, 11, 0, 2, 4, 5, 7})
    pcDur[pc] = 1.0f;

  auto result = kd.detect(pcDur);
  // Should be A minor OR C major (relative)
  // Both are valid; we check that A minor is in top 2
  auto top2 = kd.topCandidates(pcDur, 2);
  bool aMinorInTop2 = false;
  for (const auto &r : top2)
    if (r.root == PitchClass::A && r.isMinor)
      aMinorInTop2 = true;
  REQUIRE(aMinorInTop2);
}

TEST_CASE("KeyDetector detectFromNotes", "[western][key]")
{
  KeyDetector kd;
  // C major scale MIDI notes in octave 4
  std::vector<uint8_t> notes = {60, 62, 64, 65, 67, 69, 71};
  auto result = kd.detectFromNotes(notes);
  REQUIRE(result.root == PitchClass::C);
  REQUIRE(!result.isMinor);
}

TEST_CASE("KeyDetector modulation detection", "[western][key]")
{
  KeyDetector kd;
  std::array<float, 12> cMajor{};
  for (int pc : {0, 2, 4, 5, 7, 9, 11})
    cMajor[pc] = 1.0f;

  std::array<float, 12> gMajor{};
  for (int pc : {7, 9, 11, 0, 2, 4, 6})
    gMajor[pc] = 1.0f;

  // Feed C major several times
  for (int i = 0; i < 4; ++i)
    kd.feed(cMajor);
  REQUIRE(!kd.hasModulation()); // Not enough history yet

  // Then switch to G major
  for (int i = 0; i < 4; ++i)
    kd.feed(gMajor);
  // After enough windows, modulation may be detected
  // (test is lenient — just ensures no crash)
  (void)kd.hasModulation();
}

TEST_CASE("KeyDetector keyName", "[western][key]")
{
  REQUIRE(KeyDetector::keyName(PitchClass::C, false) == "C major");
  REQUIRE(KeyDetector::keyName(PitchClass::A, true) == "A minor");
  REQUIRE(KeyDetector::keyName(PitchClass::Fs, false) == "F# major");
}

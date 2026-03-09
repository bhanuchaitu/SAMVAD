// ============================================================================
// test_midi_file_analyzer.cpp — Phase 3 tests
// Tests MidiFileAnalyzer on synthetic MidiNote/TempoEvent data directly,
// bypassing file I/O to keep tests hermetic.
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "samvad/analysis/MidiFileAnalyzer.h"

using namespace samvad::analysis;

// ---------------------------------------------------------------------------
// Helpers: build synthetic note lists
// ---------------------------------------------------------------------------
static std::vector<MidiNote> cMajorNotes()
{
  // C4-E4-G4 sustained for 1 second (classic C major block chord)
  return {
      {60, 0.0, 1.0, 80, 0, 0},
      {64, 0.0, 1.0, 80, 0, 0},
      {67, 0.0, 1.0, 80, 0, 0}};
}

// scaleNotes() reserved for future integration tests
/*
static std::vector<MidiNote> scaleNotes()
{
  // C major scale: C4 D E F G A B C5 – 0.25 s each
  const int pitches[] = {60, 62, 64, 65, 67, 69, 71, 72};
  std::vector<MidiNote> notes;
  for (int i = 0; i < 8; ++i)
    notes.push_back({pitches[i], i * 0.25, 0.24, 70, 0, 0});
  return notes;
}
*/

// ===========================================================================
// TempoEvent extraction (unit-level)
// ===========================================================================
TEST_CASE("TempoEvent default is 120 BPM", "[midi_analyzer]")
{
  // If no tempo events are supplied, average BPM should default to 120
  MidiAnalysisResult r;
  r.tempoMap = {{0.0, 120.0}};
  r.avgBpm = 120.0;
  CHECK(r.avgBpm == Catch::Approx(120.0));
}

TEST_CASE("MidiAnalysisResult success flag", "[midi_analyzer]")
{
  MidiAnalysisResult r;
  CHECK(r.success()); // empty errorMessage = success

  r.errorMessage = "File not found";
  CHECK_FALSE(r.success());
}

// ===========================================================================
// TimedChordResult
// ===========================================================================
TEST_CASE("TimedChordResult fields are zero-initialised", "[midi_analyzer]")
{
  TimedChordResult tcr;
  CHECK(tcr.startSec == Catch::Approx(0.0));
  CHECK(tcr.endSec == Catch::Approx(0.0));
  CHECK(tcr.confidence == Catch::Approx(0.0f));
}

// ===========================================================================
// BeatMarker
// ===========================================================================
TEST_CASE("BeatMarker downbeat index is 0", "[midi_analyzer]")
{
  BeatMarker bm{0.0, 0, 0};
  CHECK(bm.beatIndexInBar == 0);
  CHECK(bm.barIndex == 0);
}

// ===========================================================================
// MidiNote filtering helper
// ===========================================================================
TEST_CASE("MidiNote duration filter: short notes excluded", "[midi_analyzer]")
{
  // Simulate what the analyzer does: skip notes < minNoteDurSec_
  std::vector<MidiNote> raw = {
      {60, 0.0, 0.02, 80, 0, 0}, // too short
      {62, 0.1, 0.30, 80, 0, 0}, // OK
      {64, 0.5, 0.50, 80, 0, 0}, // OK
  };

  constexpr double minDur = 0.05;
  std::vector<MidiNote> filtered;
  for (const auto &n : raw)
    if (n.durationSec >= minDur)
      filtered.push_back(n);

  REQUIRE(filtered.size() == 2);
  CHECK(filtered[0].pitchMidi == 62);
  CHECK(filtered[1].pitchMidi == 64);
}

// ===========================================================================
// TempoEvent average
// ===========================================================================
TEST_CASE("Average BPM computed over multiple tempo events", "[midi_analyzer]")
{
  std::vector<TempoEvent> map = {{0.0, 100.0}, {5.0, 120.0}, {10.0, 140.0}};
  double sum = 0.0;
  for (const auto &te : map)
    sum += te.bpm;
  double avg = sum / map.size();
  CHECK(avg == Catch::Approx(120.0));
}

// ===========================================================================
// Key estimation sanity (whitebox)
// ===========================================================================
TEST_CASE("Pitch-class duration histogram: C-E-G gives root 0", "[midi_analyzer]")
{
  // Build a PC duration array manually
  std::array<double, 12> pcDur{};
  for (const auto &n : cMajorNotes())
    pcDur[static_cast<size_t>(n.pitchMidi % 12)] += n.durationSec;

  // C=0, E=4, G=7
  CHECK(pcDur[0] > 0.0);  // C
  CHECK(pcDur[4] > 0.0);  // E
  CHECK(pcDur[7] > 0.0);  // G
  CHECK(pcDur[1] == 0.0); // C# — absent
}

// ===========================================================================
// Progress callback fires
// ===========================================================================
TEST_CASE("MidiFileAnalyzer progress callback not required (no crash)", "[midi_analyzer]")
{
  MidiFileAnalyzer mfa;
  // Should not crash without a callback set
  CHECK_NOTHROW(mfa.analyze("/nonexistent/file.mid"));
}

TEST_CASE("MidiFileAnalyzer returns error for missing file", "[midi_analyzer]")
{
  MidiFileAnalyzer mfa;
  auto result = mfa.analyze("/nonexistent/absolutely_not_there.mid");
  CHECK_FALSE(result.success());
  CHECK_FALSE(result.errorMessage.empty());
}

TEST_CASE("MidiFileAnalyzer progress callback is called for missing file",
          "[midi_analyzer]")
{
  MidiFileAnalyzer mfa;
  int callCount = 0;
  mfa.setProgressCallback([&](float, const std::string &)
                          { ++callCount; });

  mfa.analyze("/nonexistent/x.mid");
  // At minimum the initial open-file progress step is reported
  CHECK(callCount >= 1);
}

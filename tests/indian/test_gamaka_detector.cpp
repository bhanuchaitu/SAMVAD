// ============================================================================
// SAMVAD — GamakaDetector Tests  (Phase 2)
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/indian/GamakaDetector.h"
#include "samvad/common/MusicTypes.h"

using namespace samvad;

// Helper: build a NoteEvent
static NoteEvent makeNote(uint8_t note, uint8_t vel, double ts, bool on = true)
{
  NoteEvent e;
  e.note = note;
  e.velocity = vel;
  e.timestamp = ts;
  e.isNoteOn = on;
  return e;
}

static PitchBendEvent makeBend(float cents, double ts)
{
  return PitchBendEvent{cents, ts};
}

TEST_CASE("GamakaDetector initial state", "[indian][gamaka]")
{
  GamakaDetector gd;
  REQUIRE(!gd.isActive());
  auto events = gd.consume();
  REQUIRE(events.empty());
}

TEST_CASE("GamakaDetector detect Kan (grace note)", "[indian][gamaka]")
{
  GamakaDetector gd;

  // A very short note (30ms) followed by the target note
  gd.processNote(makeNote(64, 80, 0.000)); // short grace (E4)
  gd.processNote(makeNote(65, 90, 0.030)); // target (F4) after 30ms

  auto events = gd.consume();
  bool foundKan = false;
  for (const auto &e : events)
    if (e.type == GamakaType::Kan)
      foundKan = true;

  REQUIRE(foundKan);
}

TEST_CASE("GamakaDetector detect Nokku (loud stressed note)", "[indian][gamaka]")
{
  GamakaDetector gd;
  gd.setSensitivity(0.5f);

  gd.processNote(makeNote(60, 120, 0.0)); // loud note
  auto events = gd.consume();

  bool foundNokku = false;
  for (const auto &e : events)
    if (e.type == GamakaType::Nokku)
      foundNokku = true;

  REQUIRE(foundNokku);
}

TEST_CASE("GamakaDetector detect Kampita (oscillation)", "[indian][gamaka]")
{
  GamakaDetector gd;
  gd.setMinKampitaOscillations(2);

  // Feed a base note FIRST so processPitchBend has a reference swara.
  // (processPitchBend returns early when recentNotes_ is empty.)
  gd.processNote(makeNote(60, 80, 0.0));

  // Simulate rapid pitch oscillation ±30 cents at ~10 Hz
  double t = 0.0;
  for (int i = 0; i < 10; ++i)
  {
    float sign = (i % 2 == 0) ? 1.0f : -1.0f;
    gd.processPitchBend(makeBend(sign * 30.0f, t));
    t += 0.05; // 50ms per event
  }

  auto events = gd.consume();
  bool foundKampita = false;
  for (const auto &e : events)
    if (e.type == GamakaType::Kampita)
      foundKampita = true;

  REQUIRE(foundKampita);
}

TEST_CASE("GamakaDetector detect Meend (monotonic glide)", "[indian][gamaka]")
{
  GamakaDetector gd;
  gd.setGlideThresholdCents(50.0f);

  gd.processNote(makeNote(60, 80, 0.0));

  // Monotonic upward pitch bend: 0 → 200 cents over 0.5 seconds
  double t = 0.0;
  for (int i = 0; i <= 8; ++i)
  {
    gd.processPitchBend(makeBend(static_cast<float>(i) * 25.0f, t));
    t += 0.06;
  }

  auto events = gd.consume();
  bool foundMeend = false;
  for (const auto &e : events)
    if (e.type == GamakaType::Meend)
      foundMeend = true;

  REQUIRE(foundMeend);
}

TEST_CASE("GamakaDetector reset clears state", "[indian][gamaka]")
{
  GamakaDetector gd;
  gd.processNote(makeNote(60, 120, 0.0));
  gd.reset();

  REQUIRE(!gd.isActive());
  REQUIRE(gd.consume().empty());
}

// ============================================================================
// SAMVAD — Temporal Buffer Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "samvad/core/TemporalBuffer.h"

using namespace samvad;

TEST_CASE("TemporalBuffer basic operations", "[core][temporal]")
{
    TemporalBufferConfig config;
    config.windowSizeMs = 200.0;
    config.lookAheadMs = 50.0;
    config.stabilityThreshold = 0.5f;
    config.minConsensusCount = 2;

    TemporalBuffer buffer(config);

    SECTION("Initial state")
    {
        REQUIRE(buffer.snapshotCount() == 0);
        REQUIRE_FALSE(buffer.getStableChord().has_value());
        REQUIRE_FALSE(buffer.getRawDetection().has_value());
    }

    SECTION("Single detection not stable")
    {
        Chord chord;
        chord.root = PitchClass::C;
        chord.quality = ChordQuality::Major;
        chord.confidence = 0.9f;
        chord.timestamp = 0.0;

        buffer.update(chord);

        // Single detection shouldn't meet consensus of 2
        REQUIRE_FALSE(buffer.getStableChord().has_value());
        REQUIRE(buffer.getRawDetection().has_value());
    }

    SECTION("Consensus reached")
    {
        Chord chord;
        chord.root = PitchClass::C;
        chord.quality = ChordQuality::Major;
        chord.confidence = 0.8f;

        chord.timestamp = 0.0;
        buffer.update(chord);

        chord.timestamp = 0.01;
        buffer.update(chord);

        // Two detections of the same chord → stable
        auto stable = buffer.getStableChord();
        REQUIRE(stable.has_value());
        REQUIRE(stable->root == PitchClass::C);
        REQUIRE(stable->quality == ChordQuality::Major);
    }

    SECTION("Low confidence rejected")
    {
        Chord chord;
        chord.root = PitchClass::D;
        chord.quality = ChordQuality::Minor;
        chord.confidence = 0.2f; // Below threshold

        chord.timestamp = 0.0;
        buffer.update(chord);
        chord.timestamp = 0.01;
        buffer.update(chord);

        // Confidence too low
        REQUIRE_FALSE(buffer.getStableChord().has_value());
    }

    SECTION("Reset clears everything")
    {
        Chord chord;
        chord.root = PitchClass::G;
        chord.quality = ChordQuality::Dominant7;
        chord.confidence = 0.9f;
        chord.timestamp = 0.0;
        buffer.update(chord);
        chord.timestamp = 0.01;
        buffer.update(chord);

        buffer.reset();
        REQUIRE(buffer.snapshotCount() == 0);
        REQUIRE_FALSE(buffer.getStableChord().has_value());
    }
}

TEST_CASE("TemporalBuffer snapshot pruning", "[core][temporal]")
{
    TemporalBufferConfig config;
    config.windowSizeMs = 100.0; // 100ms window
    config.lookAheadMs = 0.0;

    TemporalBuffer buffer(config);

    NoteSnapshot snap;
    snap.pitchClasses.set(PitchClass::C);

    // Add snapshots over 200ms
    for (int i = 0; i < 20; ++i)
    {
        snap.timestamp = i * 0.01; // 10ms apart
        buffer.pushSnapshot(snap);
    }

    // Only ~100ms worth should remain (about 10 snapshots)
    REQUIRE(buffer.snapshotCount() <= 12);
}

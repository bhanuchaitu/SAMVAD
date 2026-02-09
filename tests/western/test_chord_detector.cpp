// ============================================================================
// SAMVAD — Chord Detector Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/western/ChordDetector.h"
#include "samvad/common/MusicTypes.h"

using namespace samvad;

static PitchClassSet makePCS(std::initializer_list<int> notes)
{
    PitchClassSet pcs;
    for (int n : notes)
        pcs.set(static_cast<PitchClass>(n % 12));
    return pcs;
}

TEST_CASE("ChordDetector detects triads", "[western][detector]")
{
    ChordDetector detector;

    SECTION("C Major")
    {
        auto result = detector.detect(makePCS({0, 4, 7}), PitchClass::C);
        REQUIRE(result.quality == ChordQuality::Major);
        REQUIRE(result.root == PitchClass::C);
        REQUIRE(result.confidence > 0.5f);
    }

    SECTION("A Minor")
    {
        auto result = detector.detect(makePCS({9, 0, 4}), PitchClass::A);
        REQUIRE(result.quality == ChordQuality::Minor);
        REQUIRE(result.root == PitchClass::A);
    }

    SECTION("B Diminished")
    {
        auto result = detector.detect(makePCS({11, 2, 5}), PitchClass::B);
        REQUIRE(result.quality == ChordQuality::Diminished);
    }

    SECTION("C Augmented")
    {
        auto result = detector.detect(makePCS({0, 4, 8}), PitchClass::C);
        REQUIRE(result.quality == ChordQuality::Augmented);
    }

    SECTION("D Suspended 4th")
    {
        auto result = detector.detect(makePCS({2, 7, 9}), PitchClass::D);
        REQUIRE(result.quality == ChordQuality::Sus4);
    }
}

TEST_CASE("ChordDetector detects 7th chords", "[western][detector]")
{
    ChordDetector detector;

    SECTION("G Dominant 7")
    {
        auto result = detector.detect(makePCS({7, 11, 2, 5}), PitchClass::G);
        REQUIRE(result.quality == ChordQuality::Dominant7);
        REQUIRE(result.root == PitchClass::G);
    }

    SECTION("C Major 7")
    {
        auto result = detector.detect(makePCS({0, 4, 7, 11}), PitchClass::C);
        REQUIRE(result.quality == ChordQuality::Major7);
    }

    SECTION("D Minor 7")
    {
        auto result = detector.detect(makePCS({2, 5, 9, 0}), PitchClass::D);
        REQUIRE(result.quality == ChordQuality::Minor7);
    }
}

TEST_CASE("ChordDetector top-N candidates", "[western][detector]")
{
    ChordDetector detector;

    auto pcs = makePCS({0, 4, 7}); // C-E-G
    auto candidates = detector.detectTopN(pcs, 3);

    REQUIRE_FALSE(candidates.empty());
    REQUIRE(candidates[0].root == PitchClass::C);
    REQUIRE(candidates[0].quality == ChordQuality::Major);
}

TEST_CASE("ChordDetector handles empty input", "[western][detector]")
{
    ChordDetector detector;
    PitchClassSet empty;

    auto result = detector.detect(empty);
    REQUIRE(result.quality == ChordQuality::Unknown);
    REQUIRE(result.confidence == 0.0f);
}

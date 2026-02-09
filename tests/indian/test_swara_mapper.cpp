// ============================================================================
// SAMVAD — Swara Mapper Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/indian/SwaraMapper.h"
#include "samvad/common/MusicTypes.h"

using namespace samvad;

TEST_CASE("SwaraMapper with tonic C", "[indian][swara]")
{
    SwaraMapper mapper(PitchClass::C);

    SECTION("Sa maps to tonic")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::C) == Swara::Sa);
    }

    SECTION("Pa maps to perfect 5th")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::G) == Swara::Pa);
    }

    SECTION("Shuddh Ga maps to major 3rd")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::E) == Swara::Ga);
    }

    SECTION("Komal ga maps to minor 3rd")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::Ds) == Swara::ga);
    }

    SECTION("Teevra Ma maps to tritone")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::Fs) == Swara::ma);
    }

    SECTION("Round-trip: swara → pitchclass → swara")
    {
        for (int i = 0; i < 12; ++i)
        {
            auto swara = static_cast<Swara>(i);
            auto pc = mapper.toPitchClass(swara);
            auto backToSwara = mapper.fromPitchClass(pc);
            REQUIRE(backToSwara == swara);
        }
    }

    SECTION("MIDI note mapping")
    {
        REQUIRE(mapper.fromMidiNote(60) == Swara::Sa); // C4
        REQUIRE(mapper.fromMidiNote(67) == Swara::Pa); // G4
        REQUIRE(mapper.fromMidiNote(72) == Swara::Sa); // C5 (octave above)
    }
}

TEST_CASE("SwaraMapper with tonic D", "[indian][swara]")
{
    SwaraMapper mapper(PitchClass::D);

    SECTION("D is Sa")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::D) == Swara::Sa);
    }

    SECTION("A is Pa (5th above D)")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::A) == Swara::Pa);
    }

    SECTION("F# is Ga (major 3rd above D)")
    {
        REQUIRE(mapper.fromPitchClass(PitchClass::Fs) == Swara::Ga);
    }
}

TEST_CASE("SwaraMapper names", "[indian][swara]")
{
    REQUIRE(SwaraMapper::getSwaraAbbrev(Swara::Sa) == "Sa");
    REQUIRE(SwaraMapper::getSwaraAbbrev(Swara::Pa) == "Pa");
    REQUIRE(SwaraMapper::getSwaraAbbrev(Swara::Ga) == "Ga");
    REQUIRE(SwaraMapper::getSwaraAbbrev(Swara::ga) == "ga");
    REQUIRE(SwaraMapper::getSwaraName(Swara::Sa) == "Shadja");
}

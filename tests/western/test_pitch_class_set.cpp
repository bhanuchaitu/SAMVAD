// ============================================================================
// SAMVAD — PitchClassSet Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "samvad/western/PitchClassSet.h"
#include "samvad/common/MusicTypes.h"

using namespace samvad;

TEST_CASE("PitchClassSet basic operations", "[western][pcs]")
{
    PitchClassSet pcs;

    SECTION("Empty set")
    {
        REQUIRE(pcs.count() == 0);
        REQUIRE(pcs.bits == 0);
    }

    SECTION("Set and check")
    {
        pcs.set(PitchClass::C);
        pcs.set(PitchClass::E);
        pcs.set(PitchClass::G);

        REQUIRE(pcs.has(PitchClass::C));
        REQUIRE(pcs.has(PitchClass::E));
        REQUIRE(pcs.has(PitchClass::G));
        REQUIRE_FALSE(pcs.has(PitchClass::D));
        REQUIRE(pcs.count() == 3);
    }

    SECTION("Clear")
    {
        pcs.set(PitchClass::C);
        pcs.set(PitchClass::E);
        pcs.clear(PitchClass::C);
        REQUIRE_FALSE(pcs.has(PitchClass::C));
        REQUIRE(pcs.has(PitchClass::E));
    }

    SECTION("Transpose")
    {
        pcs.set(PitchClass::C); // bit 0
        pcs.set(PitchClass::E); // bit 4
        pcs.set(PitchClass::G); // bit 7

        auto transposed = pcs.transposed(2);     // Up a whole step
        REQUIRE(transposed.has(PitchClass::D));  // 0+2
        REQUIRE(transposed.has(PitchClass::Fs)); // 4+2
        REQUIRE(transposed.has(PitchClass::A));  // 7+2
        REQUIRE(transposed.count() == 3);
    }

    SECTION("Transpose wrap-around")
    {
        pcs.set(PitchClass::B); // bit 11
        auto t = pcs.transposed(1);
        REQUIRE(t.has(PitchClass::C)); // 11+1 = 12 → 0
    }
}

TEST_CASE("PCS utility functions", "[western][pcs]")
{
    using namespace pcs;

    SECTION("fromMidiNotes")
    {
        auto set = fromMidiNotes({60, 64, 67}); // C4, E4, G4
        REQUIRE(set.has(PitchClass::C));
        REQUIRE(set.has(PitchClass::E));
        REQUIRE(set.has(PitchClass::G));
        REQUIRE(set.count() == 3);
    }

    SECTION("toVector")
    {
        PitchClassSet pcs;
        pcs.set(PitchClass::C);
        pcs.set(PitchClass::E);
        pcs.set(PitchClass::G);

        auto vec = toVector(pcs);
        REQUIRE(vec.size() == 3);
        REQUIRE(vec[0] == PitchClass::C);
        REQUIRE(vec[1] == PitchClass::E);
        REQUIRE(vec[2] == PitchClass::G);
    }

    SECTION("Jaccard similarity")
    {
        PitchClassSet a, b;
        a.set(PitchClass::C);
        a.set(PitchClass::E);
        a.set(PitchClass::G);
        b.set(PitchClass::C);
        b.set(PitchClass::E);
        b.set(PitchClass::G);

        REQUIRE(jaccardSimilarity(a, b) == 1.0f);

        PitchClassSet c;
        c.set(PitchClass::D);
        c.set(PitchClass::Fs);
        c.set(PitchClass::A);

        REQUIRE(jaccardSimilarity(a, c) == 0.0f);
    }

    SECTION("isSubset")
    {
        PitchClassSet sub, super;
        sub.set(PitchClass::C);
        sub.set(PitchClass::E);
        super.set(PitchClass::C);
        super.set(PitchClass::E);
        super.set(PitchClass::G);

        REQUIRE(isSubset(sub, super));
        REQUIRE_FALSE(isSubset(super, sub));
    }

    SECTION("complement")
    {
        PitchClassSet pcs;
        pcs.set(PitchClass::C);
        auto comp = complement(pcs);
        REQUIRE_FALSE(comp.has(PitchClass::C));
        REQUIRE(comp.count() == 11);
    }
}

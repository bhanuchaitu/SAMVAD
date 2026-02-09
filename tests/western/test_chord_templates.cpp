// ============================================================================
// SAMVAD — Chord Templates Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/western/ChordTemplates.h"

using namespace samvad;

TEST_CASE("ChordTemplateDatabase initialization", "[western][templates]")
{
    ChordTemplateDatabase db;

    SECTION("Has templates")
    {
        REQUIRE(db.size() > 20); // At minimum ~30 templates
    }

    SECTION("Can find major triads")
    {
        auto majors = db.getByQuality(ChordQuality::Major);
        REQUIRE_FALSE(majors.empty());

        // Major triad: root, major 3rd, perfect 5th
        bool foundTriad = false;
        for (auto *t : majors)
        {
            if (t->intervals.count() == 3 &&
                t->intervals.has(PitchClass::C) && // root (0)
                t->intervals.has(PitchClass::E) && // major 3rd (4)
                t->intervals.has(PitchClass::G))
            { // perfect 5th (7)
                foundTriad = true;
                break;
            }
        }
        REQUIRE(foundTriad);
    }

    SECTION("Can find minor triads")
    {
        auto minors = db.getByQuality(ChordQuality::Minor);
        REQUIRE_FALSE(minors.empty());
    }

    SECTION("Can find dominant 7th")
    {
        auto dom7s = db.getByQuality(ChordQuality::Dominant7);
        REQUIRE_FALSE(dom7s.empty());
    }

    SECTION("Template transposition")
    {
        // A major triad at root C: C-E-G (0,4,7)
        // Transposed to D: D-F#-A (2,6,9)
        auto majors = db.getByQuality(ChordQuality::Major);
        REQUIRE_FALSE(majors.empty());

        for (auto *t : majors)
        {
            if (t->intervals.count() == 3)
            {
                auto atD = t->atRoot(PitchClass::D);
                REQUIRE(atD.has(PitchClass::D));
                REQUIRE(atD.has(PitchClass::Fs));
                REQUIRE(atD.has(PitchClass::A));
                break;
            }
        }
    }
}

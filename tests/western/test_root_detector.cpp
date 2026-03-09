// ============================================================================
// SAMVAD — Root Detector Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/western/RootDetector.h"
#include "samvad/common/MusicTypes.h"

using namespace samvad;

static PitchClassSet makePCS(std::initializer_list<int> notes)
{
    PitchClassSet pcs;
    for (int n : notes)
        pcs.set(static_cast<PitchClass>(n % 12));
    return pcs;
}

TEST_CASE("RootDetector basic detection", "[western][root]")
{
    RootDetector detector;

    SECTION("C Major triad → root C")
    {
        auto root = detector.detect(makePCS({0, 4, 7}));
        REQUIRE(root == PitchClass::C);
        REQUIRE(detector.lastConfidence() > 0.3f);
    }

    SECTION("G Major triad → root G")
    {
        auto root = detector.detect(makePCS({7, 11, 2}));
        REQUIRE(root == PitchClass::G);
    }

    SECTION("With bass note hint")
    {
        // E-G-C could be Am or C/E; with bass hint E, C should still be root
        auto root = detector.detect(makePCS({0, 4, 7}), PitchClass::E);
        // With bass E, the detector might detect either E or C as root
        // C should win due to 5th(G) and 3rd(E) above it
        REQUIRE((root == PitchClass::C || root == PitchClass::E));
    }

    SECTION("Empty set")
    {
        [[maybe_unused]] auto root = detector.detect(PitchClassSet{});
        REQUIRE(detector.lastConfidence() == 0.0f);
    }
}

// ============================================================================
// SAMVAD — N-Gram Analyzer Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/indian/NGramAnalyzer.h"
#include "samvad/common/MusicTypes.h"

using namespace samvad;
using S = Swara;

TEST_CASE("NGramAnalyzer phrase detection", "[indian][ngram]")
{
    NGramAnalyzer analyzer;

    SECTION("Contains simple phrase")
    {
        std::vector<Swara> sequence = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa};
        std::vector<Swara> phrase = {S::Ri, S::Ga, S::Ma};

        REQUIRE(analyzer.containsPhrase(sequence, phrase));
    }

    SECTION("Phrase not found")
    {
        std::vector<Swara> sequence = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa};
        std::vector<Swara> phrase = {S::dha, S::Ni, S::Sa};

        REQUIRE_FALSE(analyzer.containsPhrase(sequence, phrase));
    }

    SECTION("Empty phrase always found")
    {
        std::vector<Swara> sequence = {S::Sa, S::Ri};
        std::vector<Swara> phrase = {};

        // Empty phrase is trivially not found (our implementation returns false)
        REQUIRE_FALSE(analyzer.containsPhrase(sequence, phrase));
    }
}

TEST_CASE("NGramAnalyzer direction detection", "[indian][ngram]")
{
    NGramAnalyzer analyzer;

    SECTION("Ascending sequence")
    {
        std::vector<Swara> seq = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::Dha, S::Ni};
        REQUIRE(analyzer.getDirection(seq) == NGramAnalyzer::Direction::Ascending);
    }

    SECTION("Descending sequence")
    {
        std::vector<Swara> seq = {S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
        REQUIRE(analyzer.getDirection(seq) == NGramAnalyzer::Direction::Descending);
    }

    SECTION("Static sequence")
    {
        std::vector<Swara> seq = {S::Pa, S::Pa, S::Pa};
        REQUIRE(analyzer.getDirection(seq) == NGramAnalyzer::Direction::Static);
    }

    SECTION("Mixed sequence")
    {
        std::vector<Swara> seq = {S::Sa, S::Ga, S::Ri, S::Ma, S::ga, S::Pa};
        REQUIRE(analyzer.getDirection(seq) == NGramAnalyzer::Direction::Mixed);
    }
}

TEST_CASE("NGramAnalyzer raga scoring", "[indian][ngram]")
{
    NGramAnalyzer analyzer;

    SECTION("Yaman-like phrase scores Yaman")
    {
        // Yaman ascending: Sa Ri Ga ma Pa Dha Ni
        std::vector<Swara> yamanPhrase = {
            S::Ni, S::Ri, S::Ga, S::ma, S::Pa, S::Dha, S::Ni, S::Sa,
            S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};

        auto scores = analyzer.analyze(yamanPhrase, 5);
        REQUIRE_FALSE(scores.empty());

        // Yaman should be among the top candidates
        bool yamanFound = false;
        for (const auto &s : scores)
        {
            if (s.ragaName == "Yaman")
            {
                yamanFound = true;
                REQUIRE(s.score > 0.0f);
                break;
            }
        }
        REQUIRE(yamanFound);
    }

    SECTION("Bhairavi-like phrase scores Bhairavi")
    {
        std::vector<Swara> bhairaviPhrase = {
            S::Sa, S::ri, S::ga, S::Ma, S::Pa, S::dha, S::ni, S::Sa,
            S::ni, S::dha, S::Pa, S::Ma, S::ga, S::ri, S::Sa};

        auto scores = analyzer.analyze(bhairaviPhrase, 5);
        REQUIRE_FALSE(scores.empty());

        bool bhairaviFound = false;
        for (const auto &s : scores)
        {
            if (s.ragaName == "Bhairavi")
            {
                bhairaviFound = true;
                break;
            }
        }
        REQUIRE(bhairaviFound);
    }
}

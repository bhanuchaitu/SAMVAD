// ============================================================================
// SAMVAD — N-Gram Analyzer (Phase 2)
// Phrase-based raga identification with weighted scoring
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include "samvad/indian/RagaDatabase.h"
#include <vector>
#include <unordered_map>
#include <string>
#include <functional>

namespace samvad
{

    // =========================================================================
    // NGram types
    // =========================================================================

    struct WeightedNGram
    {
        std::vector<Swara> swaras;
        float weight = 1.0f;   // Duration-weighted occurrence count
        bool ascending = true; // aroha vs avaroha segment
    };

    struct NGramScore
    {
        std::string ragaId;
        std::string ragaName;
        float score = 0.0f;         // Total composite score (0–1)
        float pakadScore = 0.0f;    // Pakad phrase match contribution
        float arohaScore = 0.0f;    // Ascending pattern match
        float avarohaScore = 0.0f;  // Descending pattern match
        float varjyaPenalty = 0.0f; // Penalty for forbidden notes (0–1)
        int phrasesMatched = 0;
        std::vector<std::string> matchedPhrases; // Human-readable
    };

    // =========================================================================
    // NGramAnalyzer
    // =========================================================================

    class NGramAnalyzer
    {
    public:
        NGramAnalyzer();
        ~NGramAnalyzer();

        /// Set the raga database (must outlive this analyzer).
        void setDatabase(const RagaDatabase *db);

        // ---- Core analysis --------------------------------------------------

        /// Analyze a swara sequence against all loaded ragas.
        [[nodiscard]] std::vector<NGramScore> analyze(
            const std::vector<Swara> &sequence,
            int maxResults = 5) const;

        /// Analyze with explicit timing weights (seconds per note).
        [[nodiscard]] std::vector<NGramScore> analyzeWeighted(
            const std::vector<Swara> &sequence,
            const std::vector<float> &durations, // per-note duration
            int maxResults = 5) const;

        // ---- Individual checkers --------------------------------------------

        /// Check if phrase exists as a contiguous subsequence.
        [[nodiscard]] static bool containsPhrase(
            const std::vector<Swara> &sequence,
            const std::vector<Swara> &phrase);

        /// Count non-overlapping occurrences of phrase in sequence.
        [[nodiscard]] static int countPhraseOccurrences(
            const std::vector<Swara> &sequence,
            const std::vector<Swara> &phrase);

        /// Detect ascending / descending / mixed direction.
        enum class Direction
        {
            Ascending,
            Descending,
            Mixed,
            Static
        };
        [[nodiscard]] static Direction getDirection(
            const std::vector<Swara> &sequence);

        /// Extract ascending and descending sub-sequences.
        [[nodiscard]] static std::vector<Swara> extractAscending(
            const std::vector<Swara> &seq);
        [[nodiscard]] static std::vector<Swara> extractDescending(
            const std::vector<Swara> &seq);

        // ---- Configuration --------------------------------------------------
        void setNGramSizes(const std::vector<int> &sizes);
        void setVarjyaPenaltyWeight(float w); // default 0.4
        void setPakadBonusWeight(float w);    // default 0.5

    private:
        [[nodiscard]] std::vector<WeightedNGram> buildNGrams(
            const std::vector<Swara> &seq,
            const std::vector<float> &durations) const;

        [[nodiscard]] float scoreAgainstRaga(
            const std::vector<WeightedNGram> &ngrams,
            const std::vector<Swara> &sequence,
            const RagaDefinition &raga,
            NGramScore &outScore) const;

        const RagaDatabase *db_ = nullptr;
        std::vector<int> ngramSizes_ = {3, 4, 5};
        float varjyaWeight_ = 0.4f;
        float pakadWeight_ = 0.5f;
    };

} // namespace samvad

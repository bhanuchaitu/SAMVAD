// ============================================================================
// SAMVAD — N-Gram Analyzer
// Phrase-based raga identification using n-gram patterns
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <unordered_map>
#include <string>

namespace samvad
{

    /// Result of n-gram analysis for a raga candidate.
    struct NGramScore
    {
        std::string ragaName;
        float score = 0.0f;        // Overall match score (0–1)
        float arohaMatch = 0.0f;   // Ascending phrase match
        float avarohaMatch = 0.0f; // Descending phrase match
        int phrasesMatched = 0;    // Number of characteristic phrases found
    };

    /// Analyzes swara sequences using n-gram patterns to identify ragas.
    class NGramAnalyzer
    {
    public:
        NGramAnalyzer();
        ~NGramAnalyzer();

        /// Analyze a swara sequence and return scored raga candidates.
        [[nodiscard]] std::vector<NGramScore> analyze(
            const std::vector<Swara> &sequence,
            int maxResults = 5) const;

        /// Check if a specific phrase exists in the sequence.
        [[nodiscard]] bool containsPhrase(
            const std::vector<Swara> &sequence,
            const std::vector<Swara> &phrase) const;

        /// Get the direction (ascending/descending/mixed) of a sequence.
        enum class Direction
        {
            Ascending,
            Descending,
            Mixed,
            Static
        };
        [[nodiscard]] Direction getDirection(const std::vector<Swara> &sequence) const;

        /// Set the n-gram sizes to use (default: 3, 4, 5).
        void setNGramSizes(const std::vector<int> &sizes);

    private:
        /// Build n-grams from a sequence.
        std::vector<std::vector<Swara>> buildNGrams(
            const std::vector<Swara> &sequence, int n) const;

        std::vector<int> ngramSizes_ = {3, 4, 5};
    };

} // namespace samvad

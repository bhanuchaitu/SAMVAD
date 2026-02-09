// ============================================================================
// SAMVAD — NGramAnalyzer.cpp
// Phrase-based raga identification using n-gram patterns
// ============================================================================
#include "samvad/indian/NGramAnalyzer.h"
#include "samvad/indian/RagaDatabase.h"
#include <algorithm>
#include <unordered_map>
#include <cmath>

namespace samvad
{

    NGramAnalyzer::NGramAnalyzer() = default;
    NGramAnalyzer::~NGramAnalyzer() = default;

    std::vector<NGramScore> NGramAnalyzer::analyze(
        const std::vector<Swara> &sequence, int maxResults) const
    {

        if (sequence.size() < 3)
            return {};

        // We need a raga database to compare against.
        // Build one and score each raga.
        RagaDatabase db;
        db.loadBuiltinRagas();

        std::vector<NGramScore> scores;
        const auto &ragas = db.getAll();

        for (const auto &raga : ragas)
        {
            NGramScore score;
            score.ragaName = raga.name;
            score.score = 0.0f;
            score.phrasesMatched = 0;

            // 1. Check characteristic phrases
            for (const auto &phrase : raga.characteristicPhrases)
            {
                if (containsPhrase(sequence, phrase))
                {
                    score.phrasesMatched++;
                    score.score += 0.2f;
                }
            }

            // 2. Check aroha/avaroha membership via n-grams
            for (int nSize : ngramSizes_)
            {
                auto inputNGrams = buildNGrams(sequence, nSize);
                auto arohaNGrams = buildNGrams(raga.aroha, nSize);
                auto avarohaNGrams = buildNGrams(raga.avaroha, nSize);

                int arohaMatches = 0;
                int avarohaMatches = 0;

                for (const auto &ng : inputNGrams)
                {
                    for (const auto &aN : arohaNGrams)
                    {
                        if (ng == aN)
                        {
                            arohaMatches++;
                            break;
                        }
                    }
                    for (const auto &aN : avarohaNGrams)
                    {
                        if (ng == aN)
                        {
                            avarohaMatches++;
                            break;
                        }
                    }
                }

                if (!inputNGrams.empty())
                {
                    score.arohaMatch += static_cast<float>(arohaMatches) /
                                        static_cast<float>(inputNGrams.size());
                    score.avarohaMatch += static_cast<float>(avarohaMatches) /
                                          static_cast<float>(inputNGrams.size());
                }
            }

            // Average match across n-gram sizes
            if (!ngramSizes_.empty())
            {
                float div = static_cast<float>(ngramSizes_.size());
                score.arohaMatch /= div;
                score.avarohaMatch /= div;
            }

            // 3. Check vadi/samvadi presence
            bool hasVadi = false, hasSamvadi = false;
            for (auto s : sequence)
            {
                if (s == raga.vadi)
                    hasVadi = true;
                if (s == raga.samvadi)
                    hasSamvadi = true;
            }
            if (hasVadi)
                score.score += 0.15f;
            if (hasSamvadi)
                score.score += 0.1f;

            // 4. Check for forbidden notes (varjit swaras)
            bool hasForbidden = false;
            for (auto s : sequence)
            {
                for (auto v : raga.varjitSwaras)
                {
                    if (s == v)
                    {
                        hasForbidden = true;
                        break;
                    }
                }
                if (hasForbidden)
                    break;
            }
            if (hasForbidden)
                score.score -= 0.3f;

            // 5. Combine aroha + avaroha match
            score.score += (score.arohaMatch + score.avarohaMatch) * 0.5f;
            score.score = std::max(0.0f, std::min(1.0f, score.score));

            if (score.score > 0.05f)
            {
                scores.push_back(score);
            }
        }

        // Sort by score descending
        std::sort(scores.begin(), scores.end(),
                  [](const NGramScore &a, const NGramScore &b)
                  { return a.score > b.score; });

        if (static_cast<int>(scores.size()) > maxResults)
        {
            scores.resize(static_cast<size_t>(maxResults));
        }

        return scores;
    }

    bool NGramAnalyzer::containsPhrase(
        const std::vector<Swara> &sequence,
        const std::vector<Swara> &phrase) const
    {

        if (phrase.empty() || phrase.size() > sequence.size())
            return false;

        for (size_t i = 0; i <= sequence.size() - phrase.size(); ++i)
        {
            bool match = true;
            for (size_t j = 0; j < phrase.size(); ++j)
            {
                if (sequence[i + j] != phrase[j])
                {
                    match = false;
                    break;
                }
            }
            if (match)
                return true;
        }
        return false;
    }

    NGramAnalyzer::Direction NGramAnalyzer::getDirection(const std::vector<Swara> &sequence) const
    {
        if (sequence.size() < 2)
            return Direction::Static;

        int ascending = 0, descending = 0;
        for (size_t i = 1; i < sequence.size(); ++i)
        {
            int curr = static_cast<int>(sequence[i]);
            int prev = static_cast<int>(sequence[i - 1]);
            if (curr > prev)
                ascending++;
            else if (curr < prev)
                descending++;
        }

        int total = ascending + descending;
        if (total == 0)
            return Direction::Static;

        float ratio = static_cast<float>(ascending) / static_cast<float>(total);
        if (ratio > 0.7f)
            return Direction::Ascending;
        if (ratio < 0.3f)
            return Direction::Descending;
        return Direction::Mixed;
    }

    void NGramAnalyzer::setNGramSizes(const std::vector<int> &sizes)
    {
        ngramSizes_ = sizes;
    }

    std::vector<std::vector<Swara>> NGramAnalyzer::buildNGrams(
        const std::vector<Swara> &sequence, int n) const
    {

        std::vector<std::vector<Swara>> result;
        if (static_cast<int>(sequence.size()) < n)
            return result;

        for (size_t i = 0; i <= sequence.size() - static_cast<size_t>(n); ++i)
        {
            result.emplace_back(sequence.begin() + static_cast<ptrdiff_t>(i),
                                sequence.begin() + static_cast<ptrdiff_t>(i + n));
        }
        return result;
    }

} // namespace samvad

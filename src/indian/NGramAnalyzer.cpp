// ============================================================================
// SAMVAD â€” NGramAnalyzer.cpp  (Phase 2)
// Weighted n-gram scoring with pakad phrase matching + varjya penalty
// ============================================================================
#include "samvad/indian/NGramAnalyzer.h"
#include <algorithm>
#include <numeric>
#include <cmath>

namespace samvad
{

    NGramAnalyzer::NGramAnalyzer() = default;
    NGramAnalyzer::~NGramAnalyzer() = default;

    void NGramAnalyzer::setDatabase(const RagaDatabase *db)
    {
        db_ = db;
    }

    void NGramAnalyzer::setNGramSizes(const std::vector<int> &sizes)
    {
        ngramSizes_ = sizes;
    }

    void NGramAnalyzer::setVarjyaPenaltyWeight(float w)
    {
        varjyaWeight_ = std::clamp(w, 0.0f, 1.0f);
    }

    void NGramAnalyzer::setPakadBonusWeight(float w)
    {
        pakadWeight_ = std::clamp(w, 0.0f, 1.0f);
    }

    // ---- Static helpers ------------------------------------------------------

    bool NGramAnalyzer::containsPhrase(
        const std::vector<Swara> &seq,
        const std::vector<Swara> &phrase)
    {
        if (phrase.empty() || phrase.size() > seq.size())
            return false;
        for (size_t i = 0; i <= seq.size() - phrase.size(); ++i)
        {
            bool match = true;
            for (size_t j = 0; j < phrase.size(); ++j)
                if (seq[i + j] != phrase[j])
                {
                    match = false;
                    break;
                }
            if (match)
                return true;
        }
        return false;
    }

    int NGramAnalyzer::countPhraseOccurrences(
        const std::vector<Swara> &seq,
        const std::vector<Swara> &phrase)
    {
        if (phrase.empty() || phrase.size() > seq.size())
            return 0;
        int count = 0;
        for (size_t i = 0; i <= seq.size() - phrase.size(); ++i)
        {
            bool match = true;
            for (size_t j = 0; j < phrase.size(); ++j)
                if (seq[i + j] != phrase[j])
                {
                    match = false;
                    break;
                }
            if (match)
                ++count;
        }
        return count;
    }

    NGramAnalyzer::Direction NGramAnalyzer::getDirection(
        const std::vector<Swara> &seq)
    {
        if (seq.size() < 2)
            return Direction::Static;
        int up = 0, dn = 0;
        for (size_t i = 1; i < seq.size(); ++i)
        {
            int a = static_cast<int>(seq[i - 1]);
            int b = static_cast<int>(seq[i]);
            if (b > a)
                ++up;
            else if (b < a)
                ++dn;
        }
        if (up == 0 && dn == 0)
            return Direction::Static;
        float r = static_cast<float>(up) / static_cast<float>(up + dn);
        if (r > 0.7f)
            return Direction::Ascending;
        if (r < 0.3f)
            return Direction::Descending;
        return Direction::Mixed;
    }

    std::vector<Swara> NGramAnalyzer::extractAscending(
        const std::vector<Swara> &seq)
    {
        std::vector<Swara> out;
        for (size_t i = 0; i + 1 < seq.size(); ++i)
            if (static_cast<int>(seq[i + 1]) > static_cast<int>(seq[i]))
                out.push_back(seq[i]);
        if (!seq.empty())
            out.push_back(seq.back());
        return out;
    }

    std::vector<Swara> NGramAnalyzer::extractDescending(
        const std::vector<Swara> &seq)
    {
        std::vector<Swara> out;
        for (size_t i = 0; i + 1 < seq.size(); ++i)
            if (static_cast<int>(seq[i + 1]) < static_cast<int>(seq[i]))
                out.push_back(seq[i]);
        if (!seq.empty())
            out.push_back(seq.back());
        return out;
    }

    // ---- Internal -----------------------------------------------------------

    std::vector<WeightedNGram> NGramAnalyzer::buildNGrams(
        const std::vector<Swara> &seq,
        const std::vector<float> &durations) const
    {
        std::vector<WeightedNGram> result;
        bool hasDur = (durations.size() == seq.size());

        for (int n : ngramSizes_)
        {
            if (static_cast<int>(seq.size()) < n)
                continue;
            for (size_t i = 0; i + static_cast<size_t>(n) <= seq.size(); ++i)
            {
                WeightedNGram ng;
                ng.swaras.assign(seq.begin() + static_cast<ptrdiff_t>(i),
                                 seq.begin() + static_cast<ptrdiff_t>(i + n));
                if (hasDur)
                {
                    float total = 0.0f;
                    for (int k = 0; k < n; ++k)
                        total += durations[i + static_cast<size_t>(k)];
                    ng.weight = total;
                }
                // Detect direction of this ngram
                int up = 0, dn = 0;
                for (size_t k = 1; k < ng.swaras.size(); ++k)
                {
                    if (ng.swaras[k] > ng.swaras[k - 1])
                        ++up;
                    else if (ng.swaras[k] < ng.swaras[k - 1])
                        ++dn;
                }
                ng.ascending = (up >= dn);
                result.push_back(std::move(ng));
            }
        }
        return result;
    }

    float NGramAnalyzer::scoreAgainstRaga(
        const std::vector<WeightedNGram> &ngrams,
        const std::vector<Swara> &sequence,
        const RagaDefinition &raga,
        NGramScore &out) const
    {
        out.ragaId = raga.ragaId;
        out.ragaName = raga.name;

        // 1. N-gram match against aroha / avaroha
        float arohaHits = 0, avarohaHits = 0;
        auto inVec = [](const std::vector<Swara> &v, const std::vector<Swara> &sub) -> bool
        {
            if (sub.size() > v.size())
                return false;
            for (size_t i = 0; i + sub.size() <= v.size(); ++i)
            {
                bool ok = true;
                for (size_t j = 0; j < sub.size(); ++j)
                    if (v[i + j] != sub[j])
                    {
                        ok = false;
                        break;
                    }
                if (ok)
                    return true;
            }
            return false;
        };

        for (const auto &ng : ngrams)
        {
            if (ng.ascending && inVec(raga.aroha, ng.swaras))
                arohaHits += ng.weight;
            else if (!ng.ascending && inVec(raga.avaroha, ng.swaras))
                avarohaHits += ng.weight;
        }

        float totalWeight = 0.0f;
        for (const auto &ng : ngrams)
            totalWeight += ng.weight;
        if (totalWeight < 0.001f)
            totalWeight = static_cast<float>(ngrams.size() + 1);

        out.arohaScore = arohaHits / totalWeight;
        out.avarohaScore = avarohaHits / totalWeight;

        // 2. Vadi / samvadi presence bonus
        bool hasVadi = false, hasSamvadi = false;
        for (auto s : sequence)
        {
            if (s == raga.vadi)
                hasVadi = true;
            if (s == raga.samvadi)
                hasSamvadi = true;
        }
        float vadiBonus = (hasVadi ? 0.1f : 0.0f) + (hasSamvadi ? 0.05f : 0.0f);

        // 3. Pakad phrase matching
        float pakadTotal = 0.0f;
        for (const auto &pp : raga.pakadPhrases)
        {
            int occ = countPhraseOccurrences(sequence, pp.swaras);
            if (occ > 0)
            {
                float contrib = pp.importance * std::min(1.0f, static_cast<float>(occ));
                pakadTotal += contrib;
                out.phrasesMatched++;
                out.matchedPhrases.push_back(
                    raga.name + " pakad " + std::to_string(out.phrasesMatched));
            }
        }
        if (!raga.pakadPhrases.empty())
            pakadTotal /= static_cast<float>(raga.pakadPhrases.size());
        out.pakadScore = pakadTotal;

        // 4. Varjya (forbidden note) penalty
        float forbiddenFraction = 0.0f;
        if (!raga.varjitSwaras.empty())
        {
            int forbidden = 0;
            for (auto s : sequence)
                if (raga.isForbidden(s))
                    ++forbidden;
            forbiddenFraction = static_cast<float>(forbidden) /
                                static_cast<float>(sequence.size() + 1);
        }
        out.varjyaPenalty = forbiddenFraction;

        // 5. Composite score
        float score = (out.arohaScore + out.avarohaScore) * 0.3f + out.pakadScore * pakadWeight_ + vadiBonus - forbiddenFraction * varjyaWeight_;

        out.score = std::clamp(score, 0.0f, 1.0f);
        return out.score;
    }

    // ---- Public analysis API -----------------------------------------------

    std::vector<NGramScore> NGramAnalyzer::analyze(
        const std::vector<Swara> &sequence,
        int maxResults) const
    {
        std::vector<float> unitDurations(sequence.size(), 1.0f);
        return analyzeWeighted(sequence, unitDurations, maxResults);
    }

    std::vector<NGramScore> NGramAnalyzer::analyzeWeighted(
        const std::vector<Swara> &sequence,
        const std::vector<float> &durations,
        int maxResults) const
    {
        if (sequence.size() < 3)
            return {};

        auto ngrams = buildNGrams(sequence, durations);
        std::vector<NGramScore> scores;

        auto process = [&](const RagaDefinition &raga)
        {
            NGramScore s;
            [[maybe_unused]] float sv = scoreAgainstRaga(ngrams, sequence, raga, s);
            if (s.score > 0.01f)
                scores.push_back(std::move(s));
        };

        if (db_)
        {
            db_->forEach(process);
        }
        else
        {
            // Fallback: create a temporary database
            RagaDatabase tmp;
            tmp.loadBuiltinRagas();
            tmp.forEach(process);
        }

        std::sort(scores.begin(), scores.end(),
                  [](const NGramScore &a, const NGramScore &b)
                  {
                      return a.score > b.score;
                  });

        if (static_cast<int>(scores.size()) > maxResults)
            scores.resize(static_cast<size_t>(maxResults));

        return scores;
    }

} // namespace samvad

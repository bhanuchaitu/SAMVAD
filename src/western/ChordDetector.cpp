// ============================================================================
// SAMVAD — ChordDetector.cpp
// Template-matching chord detection engine
// ============================================================================
#include "samvad/western/ChordDetector.h"
#include "samvad/western/ChordTemplates.h"
#include "samvad/western/RootDetector.h"
#include "samvad/western/PitchClassSet.h"
#include <algorithm>
#include <cmath>

namespace samvad
{

    // Private implementation
    class ChordDetector::Impl
    {
    public:
        ChordTemplateDatabase templateDb;
        RootDetector rootDetector;
    };

    ChordDetector::ChordDetector()
        : pImpl_(std::make_unique<Impl>())
    {
    }

    ChordDetector::~ChordDetector() = default;

    Chord ChordDetector::detect(const PitchClassSet &notes) const
    {
        // Detect the root first
        PitchClass root = pImpl_->rootDetector.detect(notes);
        return matchBestTemplate(notes, root);
    }

    Chord ChordDetector::detect(const PitchClassSet &notes, PitchClass bassNote) const
    {
        PitchClass root = pImpl_->rootDetector.detect(notes, bassNote);
        Chord result = matchBestTemplate(notes, root);

        // Determine inversion from bass note
        if (bassNote != result.root)
        {
            result.bassNote = bassNote;
            // Determine inversion number
            int rootInt = static_cast<int>(result.root);
            int bassInt = static_cast<int>(bassNote);
            int interval = ((bassInt - rootInt) % 12 + 12) % 12;

            // Common inversions:
            // 1st inversion: bass = 3rd (interval 3 or 4)
            // 2nd inversion: bass = 5th (interval 7)
            // 3rd inversion: bass = 7th (interval 10 or 11)
            if (interval == 3 || interval == 4)
            {
                result.inversion = 1;
            }
            else if (interval == 7)
            {
                result.inversion = 2;
            }
            else if (interval == 10 || interval == 11)
            {
                result.inversion = 3;
            }
        }

        return result;
    }

    std::vector<Chord> ChordDetector::detectTopN(const PitchClassSet &notes,
                                                 int n,
                                                 PitchClass bassNote) const
    {
        struct ScoredChord
        {
            Chord chord;
            float score;
        };

        std::vector<ScoredChord> candidates;
        const auto &templates = pImpl_->templateDb.getAll();

        // Try each pitch class as a potential root
        for (int rootInt = 0; rootInt < NUM_PITCH_CLASSES; ++rootInt)
        {
            auto root = static_cast<PitchClass>(rootInt);
            if (!notes.has(root))
                continue;

            for (const auto &templ : templates)
            {
                PitchClassSet templateAtRoot = templ.atRoot(root);
                float score = computeMatchScore(notes, templateAtRoot);

                if (score > 0.1f)
                {
                    Chord chord;
                    chord.root = root;
                    chord.quality = templ.quality;
                    chord.confidence = score;
                    chord.bassNote = bassNote;

                    // Bass note bonus
                    if (root == bassNote)
                    {
                        score += 0.1f;
                        chord.confidence = std::min(score, 1.0f);
                    }

                    candidates.push_back({chord, score});
                }
            }
        }

        // Sort by score descending
        std::sort(candidates.begin(), candidates.end(),
                  [](const ScoredChord &a, const ScoredChord &b)
                  {
                      return a.score > b.score;
                  });

        // Return top N unique results
        std::vector<Chord> results;
        for (const auto &sc : candidates)
        {
            // Deduplicate: skip if same root+quality already listed
            bool duplicate = false;
            for (const auto &existing : results)
            {
                if (existing.root == sc.chord.root && existing.quality == sc.chord.quality)
                {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate)
            {
                results.push_back(sc.chord);
                if (static_cast<int>(results.size()) >= n)
                    break;
            }
        }

        return results;
    }

    // Private helpers

    Chord ChordDetector::matchBestTemplate(const PitchClassSet &notes, PitchClass root) const
    {
        const auto &templates = pImpl_->templateDb.getAll();
        float bestScore = -1.0f;
        const ChordTemplate *bestTemplate = nullptr;

        for (const auto &templ : templates)
        {
            PitchClassSet templateAtRoot = templ.atRoot(root);
            float score = computeMatchScore(notes, templateAtRoot);

            // Prefer templates with more notes (penalize sparse matches)
            int templateNotes = templ.intervals.count();
            int inputNotes = notes.count();

            // Bonus for matching note count
            if (templateNotes == inputNotes)
            {
                score += 0.15f;
            }
            else if (std::abs(templateNotes - inputNotes) == 1)
            {
                score += 0.05f;
            }

            if (score > bestScore)
            {
                bestScore = score;
                bestTemplate = &templ;
            }
        }

        Chord result;
        result.root = root;

        if (bestTemplate && bestScore > 0.2f)
        {
            result.quality = bestTemplate->quality;
            result.confidence = std::min(bestScore, 1.0f);
        }
        else
        {
            result.quality = ChordQuality::Unknown;
            result.confidence = 0.0f;
        }

        result.bassNote = root;
        return result;
    }

    float ChordDetector::computeMatchScore(const PitchClassSet &input,
                                           const PitchClassSet &templatePCS) const
    {
        // Jaccard similarity: |intersection| / |union|
        PitchClassSet intersection;
        intersection.bits = input.bits & templatePCS.bits;

        PitchClassSet unionSet;
        unionSet.bits = input.bits | templatePCS.bits;

        int unionCount = unionSet.count();
        if (unionCount == 0)
            return 0.0f;

        float jaccard = static_cast<float>(intersection.count()) / static_cast<float>(unionCount);

        // Also consider: what fraction of the template is covered?
        int templateCount = templatePCS.count();
        float coverage = (templateCount > 0)
                             ? static_cast<float>(intersection.count()) / static_cast<float>(templateCount)
                             : 0.0f;

        // Weighted combination: similarity + coverage
        return jaccard * 0.6f + coverage * 0.4f;
    }

} // namespace samvad

// ============================================================================
// SAMVAD — RagaDetector.cpp
// Indian Brain orchestrator: swara mapping, n-gram analysis, gamaka detection
// ============================================================================
#include "samvad/indian/RagaDetector.h"
#include "samvad/indian/SwaraMapper.h"
#include "samvad/indian/NGramAnalyzer.h"
#include "samvad/indian/GamakaDetector.h"
#include "samvad/indian/RagaDatabase.h"

#include <algorithm>

namespace samvad
{

    RagaDetector::RagaDetector(const RagaDetectorConfig &config)
        : config_(config), swaraMapper_(std::make_unique<SwaraMapper>(config.tonicPitchClass)), ngramAnalyzer_(std::make_unique<NGramAnalyzer>()), gamakaDetector_(std::make_unique<GamakaDetector>()), ragaDatabase_(std::make_unique<RagaDatabase>())
    {
        ragaDatabase_->loadBuiltinRagas();
    }

    RagaDetector::~RagaDetector() = default;

    RagaDetector::RagaDetector(RagaDetector &&) noexcept = default;
    RagaDetector &RagaDetector::operator=(RagaDetector &&) noexcept = default;

    void RagaDetector::configure(const RagaDetectorConfig &config)
    {
        config_ = config;
        swaraMapper_->setTonic(config.tonicPitchClass);
    }

    void RagaDetector::processNote(const NoteEvent &event)
    {
        if (!event.isNoteOn || event.velocity == 0)
            return;

        // Map to swara
        Swara swara = swaraMapper_->fromMidiNote(event.note);

        // Add to sequence (ring buffer style)
        if (currentSequence_.size() >= kMaxSequenceLength)
        {
            currentSequence_.erase(currentSequence_.begin());
        }
        currentSequence_.push_back(swara);

        // Feed to gamaka detector
        if (config_.enableGamakaDetection)
        {
            gamakaDetector_->processNote(event);
        }
    }

    RagaDetectionResult RagaDetector::detect()
    {
        RagaDetectionResult result;

        if (currentSequence_.size() < 3)
            return result;

        // Run n-gram analysis
        auto ngramScores = ngramAnalyzer_->analyze(currentSequence_, config_.maxCandidates);

        // Convert to RagaCandidates
        for (const auto &ns : ngramScores)
        {
            if (ns.score < config_.confidenceThreshold)
                continue;

            RagaCandidate candidate;
            candidate.ragaId = ns.ragaName;
            candidate.tradition = "hindustani";
            candidate.confidence = ns.score;

            // Check for forbidden notes
            auto ragaDef = ragaDatabase_->findByName(ns.ragaName);
            if (ragaDef.has_value())
            {
                for (auto s : currentSequence_)
                {
                    for (auto v : (*ragaDef)->varjitSwaras)
                    {
                        if (s == v)
                        {
                            candidate.hasForbiddenNotes = true;
                            break;
                        }
                    }
                    if (candidate.hasForbiddenNotes)
                        break;
                }
            }

            if (ns.phrasesMatched > 0)
            {
                candidate.matchedPhrases.push_back(
                    std::to_string(ns.phrasesMatched) + " phrases matched");
            }

            result.candidates.push_back(candidate);
        }

        return result;
    }

    void RagaDetector::reset()
    {
        currentSequence_.clear();
        gamakaDetector_->reset();
    }

} // namespace samvad

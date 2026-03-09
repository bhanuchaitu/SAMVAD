// ============================================================================
// SAMVAD â€” RagaDetector.cpp  (Phase 2)
// Orchestrates: SwaraMapper â†’ NGramAnalyzer â†’ VarjyaCheck â†’ GamakaDetector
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
        ngramAnalyzer_->setDatabase(ragaDatabase_.get());
    }

    RagaDetector::~RagaDetector() = default;
    RagaDetector::RagaDetector(RagaDetector &&) noexcept = default;
    RagaDetector &RagaDetector::operator=(RagaDetector &&) noexcept = default;

    void RagaDetector::configure(const RagaDetectorConfig &config)
    {
        config_ = config;
        swaraMapper_->setTonic(config.tonicPitchClass);
    }

    void RagaDetector::setTonic(PitchClass tonic)
    {
        config_.tonicPitchClass = tonic;
        swaraMapper_->setTonic(tonic);
    }

    void RagaDetector::setDetectionCallback(RagaDetectionCallback cb)
    {
        detectionCallback_ = std::move(cb);
    }

    void RagaDetector::processNote(const NoteEvent &event)
    {
        if (!event.isNoteOn || event.velocity == 0)
            return;

        double now = event.timestamp;
        float durationSec = (lastNoteTime_ > 0.0)
                                ? static_cast<float>(now - lastNoteTime_)
                                : 0.5f;
        lastNoteTime_ = now;

        Swara swara = swaraMapper_->fromMidiNote(event.note);

        if (currentSequence_.size() >= config_.maxSequenceLength)
        {
            currentSequence_.erase(currentSequence_.begin());
            noteDurations_.erase(noteDurations_.begin());
        }
        currentSequence_.push_back(swara);
        noteDurations_.push_back(durationSec);

        if (config_.enableGamakaDetection)
            gamakaDetector_->processNote(event);

        // Fire callback if enough notes
        if (detectionCallback_ &&
            currentSequence_.size() >= config_.minSequenceLength)
        {
            auto result = detect();
            detectionCallback_(result);
        }
    }

    void RagaDetector::processPitchBend(const PitchBendEvent &bend)
    {
        if (config_.enableGamakaDetection)
            gamakaDetector_->processPitchBend(bend);
    }

    // ---- Phase 2 detection --------------------------------------------------

    RagaDetectionResult2 RagaDetector::detect()
    {
        RagaDetectionResult2 result;
        result.timestamp = lastNoteTime_;
        result.sequenceLength = static_cast<int>(currentSequence_.size());
        result.currentSwaras = currentSequence_;

        if (currentSequence_.size() < config_.minSequenceLength)
            return result;

        std::vector<float> noteDurationsF;
        noteDurationsF.reserve(noteDurations_.size());
        for (double d : noteDurations_)
            noteDurationsF.push_back(static_cast<float>(d));
        auto ngramScores = ngramAnalyzer_->analyzeWeighted(
            currentSequence_, noteDurationsF, config_.maxCandidates);

        for (const auto &ns : ngramScores)
        {
            if (ns.score < config_.confidenceThreshold)
                continue;

            RagaCandidate2 c;
            c.ragaId = ns.ragaId;
            c.ragaName = ns.ragaName;
            c.confidence = ns.score;
            c.pakadScore = ns.pakadScore;
            c.arohaScore = ns.arohaScore;
            c.avarohaScore = ns.avarohaScore;
            c.varjyaPenalty = ns.varjyaPenalty;
            c.matchedPhrases = ns.matchedPhrases;

            auto def = ragaDatabase_->findById(ns.ragaId);
            if (def)
            {
                c.tradition = (*def)->tradition;
                c.thaat = (*def)->thaat;
                for (auto s : currentSequence_)
                    if ((*def)->isForbidden(s))
                    {
                        c.hasForbiddenNotes = true;
                        c.forbiddenNotesPitches.push_back(
                            static_cast<uint8_t>(s));
                    }
            }
            result.topCandidates.push_back(std::move(c));
        }

        if (!result.topCandidates.empty())
        {
            result.topRagaId = result.topCandidates[0].ragaId;
            result.topRagaName = result.topCandidates[0].ragaName;
            result.topConfidence = result.topCandidates[0].confidence;
        }

        // Direction
        auto dir = SwaraMapper::detectDirection(currentSequence_);
        result.isAroha = (dir == SwaraMapper::Direction::Ascending);
        result.isAvaroha = (dir == SwaraMapper::Direction::Descending);

        // Gamakas
        result.recentGamakas = gamakaDetector_->consume();

        return result;
    }

    // ---- Helpers ------------------------------------------------------------

    std::vector<Swara> RagaDetector::detectForbiddenSwaras(
        const std::string &ragaId) const
    {
        std::vector<Swara> out;
        auto def = ragaDatabase_->findById(ragaId);
        if (!def)
            return out;
        for (auto s : currentSequence_)
            if ((*def)->isForbidden(s))
                out.push_back(s);
        return out;
    }

    bool RagaDetector::isCurrentlyAroha() const
    {
        return SwaraMapper::detectDirection(currentSequence_) == SwaraMapper::Direction::Ascending;
    }

    bool RagaDetector::isCurrentlyAvaroha() const
    {
        return SwaraMapper::detectDirection(currentSequence_) == SwaraMapper::Direction::Descending;
    }

    void RagaDetector::reset()
    {
        currentSequence_.clear();
        noteDurations_.clear();
        lastNoteTime_ = 0.0;
        gamakaDetector_->reset();
    }

    // ---- Legacy compatibility -----------------------------------------------

    RagaDetectionResult RagaDetector::detect_legacy()
    {
        RagaDetectionResult legacy;
        auto r2 = detect();
        legacy.timestamp = r2.timestamp;
        for (const auto &c2 : r2.topCandidates)
        {
            RagaCandidate c;
            c.ragaId = c2.ragaId;
            c.ragaName = c2.ragaName;
            c.tradition = c2.tradition;
            c.thaat = c2.thaat;
            c.confidence = c2.confidence;
            c.hasForbiddenNotes = c2.hasForbiddenNotes;
            c.matchedPhrases = c2.matchedPhrases;
            legacy.candidates.push_back(std::move(c));
        }
        return legacy;
    }

} // namespace samvad

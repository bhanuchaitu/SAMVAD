// ============================================================================
// SAMVAD — Raga Detector (Phase 2)
// Orchestrates: SwaraMapper → NGramAnalyzer → VarjyaCheck → Scoring
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include "samvad/indian/GamakaDetector.h"
#include <vector>
#include <optional>
#include <functional>
#include <memory>

namespace samvad
{

    class SwaraMapper;
    class NGramAnalyzer;
    class GamakaDetector;
    class RagaDatabase;

    struct RagaDetectorConfig
    {
        float tonicFrequency = 261.63f; // Hz (C4)
        PitchClass tonicPitchClass = PitchClass::C;
        float confidenceThreshold = 0.05f;
        int maxCandidates = 3;
        bool enableGamakaDetection = true;
        bool enableVarjyaWarnings = true;
        size_t minSequenceLength = 4; // notes before detection fires
        size_t maxSequenceLength = 256;
    };

    // Extended result structure
    struct RagaCandidate2
    {
        std::string ragaId;
        std::string ragaName;
        std::string thaat;
        std::string tradition;
        float confidence = 0.0f;
        float pakadScore = 0.0f;
        float arohaScore = 0.0f;
        float avarohaScore = 0.0f;
        float varjyaPenalty = 0.0f;
        bool hasForbiddenNotes = false;
        std::vector<std::string> matchedPhrases;
        std::vector<uint8_t> forbiddenNotesPitches;
    };

    struct RagaDetectionResult2
    {
        std::vector<RagaCandidate2> topCandidates; // sorted by confidence desc
        std::string topRagaId;                     // convenience
        std::string topRagaName;
        float topConfidence = 0.0f;
        bool isAroha = false; // current direction
        bool isAvaroha = false;
        std::vector<Swara> currentSwaras; // last N detected swaras
        std::vector<GamakaEvent> recentGamakas;
        double timestamp = 0.0;
        int sequenceLength = 0;
    };

    using RagaDetectionCallback = std::function<void(const RagaDetectionResult2 &)>;

    class RagaDetector
    {
    public:
        explicit RagaDetector(const RagaDetectorConfig &config = {});
        ~RagaDetector();

        RagaDetector(const RagaDetector &) = delete;
        RagaDetector &operator=(const RagaDetector &) = delete;
        RagaDetector(RagaDetector &&) noexcept;
        RagaDetector &operator=(RagaDetector &&) noexcept;

        // ---- Configuration --------------------------------------------------
        void configure(const RagaDetectorConfig &config);
        void setTonic(PitchClass tonic);
        void setDetectionCallback(RagaDetectionCallback cb);

        // ---- Input ----------------------------------------------------------
        void processNote(const NoteEvent &event);
        void processPitchBend(const PitchBendEvent &bendEvent);

        // ---- Detection ------------------------------------------------------
        [[nodiscard]] RagaDetectionResult2 detect();

        /// Detect varjya (forbidden) swaras in the current sequence.
        [[nodiscard]] std::vector<Swara> detectForbiddenSwaras(
            const std::string &ragaId) const;

        /// Determine if current phrase direction is aroha or avaroha.
        [[nodiscard]] bool isCurrentlyAroha() const;
        [[nodiscard]] bool isCurrentlyAvaroha() const;

        void reset();

        // ---- Legacy compatibility (Phase 1 result type) ----------------------
        [[nodiscard]] RagaDetectionResult detect_legacy();

    private:
        RagaDetectorConfig config_;
        std::unique_ptr<SwaraMapper> swaraMapper_;
        std::unique_ptr<NGramAnalyzer> ngramAnalyzer_;
        std::unique_ptr<GamakaDetector> gamakaDetector_;
        std::unique_ptr<RagaDatabase> ragaDatabase_;

        std::vector<Swara> currentSequence_;
        std::vector<double> noteDurations_; // per-note durations (seconds)
        double lastNoteTime_ = 0.0;

        RagaDetectionCallback detectionCallback_;
    };

} // namespace samvad

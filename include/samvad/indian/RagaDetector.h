// ============================================================================
// SAMVAD — Raga Detector
// Main Indian Brain module: orchestrates raga identification
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <optional>
#include <functional>

namespace samvad
{

    class SwaraMapper;
    class NGramAnalyzer;
    class GamakaDetector;
    class RagaDatabase;

    /// Configuration for raga detection.
    struct RagaDetectorConfig
    {
        float tonicFrequency = 261.63f; // Hz (default C4)
        PitchClass tonicPitchClass = PitchClass::C;
        float confidenceThreshold = 0.3f;
        int maxCandidates = 5;
        bool enableGamakaDetection = true;
    };

    /// The Indian Brain: identifies ragas from note input.
    class RagaDetector
    {
    public:
        explicit RagaDetector(const RagaDetectorConfig &config = {});
        ~RagaDetector();

        // Non-copyable, movable
        RagaDetector(const RagaDetector &) = delete;
        RagaDetector &operator=(const RagaDetector &) = delete;
        RagaDetector(RagaDetector &&) noexcept;
        RagaDetector &operator=(RagaDetector &&) noexcept;

        /// Configure the detector.
        void configure(const RagaDetectorConfig &config);

        /// Process a new note event (call from engine thread).
        void processNote(const NoteEvent &event);

        /// Run detection cycle (call periodically, e.g., every 10ms).
        [[nodiscard]] RagaDetectionResult detect();

        /// Reset state.
        void reset();

    private:
        RagaDetectorConfig config_;
        std::unique_ptr<SwaraMapper> swaraMapper_;
        std::unique_ptr<NGramAnalyzer> ngramAnalyzer_;
        std::unique_ptr<GamakaDetector> gamakaDetector_;
        std::unique_ptr<RagaDatabase> ragaDatabase_;

        // Recent swara sequence for n-gram analysis
        std::vector<Swara> currentSequence_;
        static constexpr size_t kMaxSequenceLength = 256;
    };

} // namespace samvad

// ============================================================================
// SAMVAD — Engine (Main orchestrator)
// Coordinates all threads and processing pipelines
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include "samvad/core/TemporalBuffer.h"
#include "samvad/core/LockFreeQueue.h"
#include "samvad/core/LatencyProfiler.h"
#include "samvad/core/UIMessageQueue.h"
#include "samvad/western/ChordDetector.h"
#include "samvad/indian/RagaDetector.h"

#include <atomic>
#include <chrono>
#include <thread>
#include <memory>
#include <functional>

namespace samvad
{

    /// Engine configuration
    struct EngineConfig
    {
        TemporalBufferConfig temporalConfig;
        uint8_t handSplitPoint = MIDDLE_C; // Note below = harmony, above = melody
        bool enableWesternBrain = true;
        bool enableIndianBrain = true;
        double referenceFreqHz = DEFAULT_A4_FREQ;
    };

    /// Callback type for detection results
    using DetectionCallback = std::function<void(const DetectionResult &)>;

    /// Main engine — orchestrates MIDI input, dual-brain processing,
    /// temporal buffering, and result output.
    class Engine
    {
    public:
        Engine();
        ~Engine();

        // Non-copyable
        Engine(const Engine &) = delete;
        Engine &operator=(const Engine &) = delete;

        /// Initialize the engine with the given config.
        bool initialize(const EngineConfig &config = {});

        /// Start processing (spawns worker threads).
        void start();

        /// Stop processing (joins all threads).
        void stop();

        /// Is the engine currently running?
        [[nodiscard]] bool isRunning() const;

        /// Feed a MIDI note event into the engine (called from MIDI input thread).
        void processNoteEvent(const NoteEvent &event);

        /// Get the latest detection result (thread-safe).
        [[nodiscard]] DetectionResult getLatestResult() const;

        /// Register a callback for new detection results.
        void setDetectionCallback(DetectionCallback callback);

        /// Update engine configuration.
        void setConfig(const EngineConfig &config);

        /// Get current active note state.
        [[nodiscard]] ActiveNoteState getActiveNotes() const;

        /// Get processing latency stats (ms).
        [[nodiscard]] double getAverageLatencyMs() const;
        [[nodiscard]] double getMaxLatencyMs() const;

        /// Get the latency profiler for detailed analysis.
        [[nodiscard]] const LatencyProfiler &getLatencyProfiler() const;
        [[nodiscard]] LatencyProfiler &getLatencyProfiler();

        /// Set UI message queue for thread-safe UI updates.
        void setUIMessageQueue(UIMessageQueue *queue);

    private:
        void westernBrainLoop();
        void indianBrainLoop();
        void processDetection();
        void tryRetroCorrect(const Chord &newChord);

        EngineConfig config_;

        // Lock-free queue: MIDI thread → processing threads
        LockFreeQueue<NoteEvent, 1024> noteEventQueue_;

        // Active note state (atomic snapshot)
        ActiveNoteState activeNotes_;
        mutable std::mutex notesMutex_;

        // Temporal buffer
        TemporalBuffer temporalBuffer_;

        // Detection engines
        std::unique_ptr<ChordDetector> chordDetector_;
        std::unique_ptr<RagaDetector> ragaDetector_;

        // Latest result
        DetectionResult latestResult_;
        mutable std::mutex resultMutex_;
        DetectionCallback detectionCallback_;

        // Worker threads
        std::thread westernThread_;
        std::thread indianThread_;
        std::atomic<bool> running_{false};

        // Latency tracking
        std::atomic<double> avgLatencyMs_{0.0};
        std::atomic<double> maxLatencyMs_{0.0};
        uint64_t frameCounter_ = 0;

        // Latency profiler — detailed per-label profiling
        LatencyProfiler latencyProfiler_;

        // UI message queue (external, not owned)
        UIMessageQueue *uiMessageQueue_ = nullptr;

        // Last detection timestamp for retro-correction window
        std::chrono::steady_clock::time_point lastDetectionTime_;
        Chord lastDetectedChord_;
    };

} // namespace samvad

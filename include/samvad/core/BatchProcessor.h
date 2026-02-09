// ============================================================================
// SAMVAD — Batch Processor (Thread 5)
// Background file analysis, ML inference, pausable under load
// ============================================================================
#pragma once

#include "samvad/core/StreamingAnalyzer.h"
#include "samvad/core/UIMessageQueue.h"
#include "samvad/common/MusicTypes.h"

#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <thread>
#include <functional>
#include <memory>

namespace samvad
{

    /// A single file analysis job
    struct AnalysisJob
    {
        enum class Type
        {
            MidiFile,
            AudioFile
        };

        std::string filePath;
        Type type = Type::MidiFile;
        int priority = 0; // Higher = more important
        uint64_t jobId = 0;

        // Comparison for priority queue (higher priority first)
        bool operator<(const AnalysisJob &other) const
        {
            return priority < other.priority;
        }
    };

    /// Result of a completed analysis job
    struct AnalysisResult
    {
        uint64_t jobId = 0;
        std::string filePath;
        std::vector<Chord> chords;
        RagaDetectionResult raga;
        double totalDurationSec = 0.0;
        double analysisTimeSec = 0.0;
        bool success = false;
        std::string errorMessage;
    };

    /// Callback for completed jobs
    using JobCompleteCallback = std::function<void(const AnalysisResult &)>;

    /// Thread 5 — Batch Processor
    /// Runs background file analysis and ML inference.
    /// Pausable when system is under load (e.g., live performance priority).
    class BatchProcessor
    {
    public:
        BatchProcessor();
        ~BatchProcessor();

        // Non-copyable
        BatchProcessor(const BatchProcessor &) = delete;
        BatchProcessor &operator=(const BatchProcessor &) = delete;

        /// Initialize with a UI message queue for progress updates.
        void initialize(UIMessageQueue *uiQueue = nullptr);

        /// Start the background processing thread.
        void start();

        /// Stop the processing thread.
        void stop();

        /// Submit a file for analysis. Returns job ID.
        [[nodiscard]] uint64_t submitJob(const std::string &filePath,
                                         AnalysisJob::Type type = AnalysisJob::Type::MidiFile,
                                         int priority = 0);

        /// Cancel a specific job.
        void cancelJob(uint64_t jobId);

        /// Cancel all pending jobs.
        void cancelAll();

        /// Pause processing (yield CPU to live performance).
        void pause();

        /// Resume processing.
        void resume();

        /// Is the processor paused?
        [[nodiscard]] bool isPaused() const;

        /// Is the processor running?
        [[nodiscard]] bool isRunning() const;

        /// Get count of pending jobs.
        [[nodiscard]] size_t pendingJobCount() const;

        /// Get current job being processed (or empty string).
        [[nodiscard]] std::string currentJobPath() const;

        /// Set callback for completed jobs.
        void setJobCompleteCallback(JobCompleteCallback callback);

        /// Set streaming analyzer configuration.
        void setStreamingConfig(const StreamingConfig &config);

    private:
        void processingLoop();
        AnalysisResult processJob(const AnalysisJob &job);

        // Job queue (priority-based)
        std::priority_queue<AnalysisJob> jobQueue_;
        mutable std::mutex queueMutex_;
        std::condition_variable queueCV_;

        // Current job
        std::string currentJobPath_;
        mutable std::mutex currentJobMutex_;

        // Thread control
        std::thread processingThread_;
        std::atomic<bool> running_{false};
        std::atomic<bool> paused_{false};
        std::atomic<uint64_t> nextJobId_{1};

        // Cancelled jobs
        std::vector<uint64_t> cancelledJobs_;
        std::mutex cancelMutex_;

        // Dependencies
        UIMessageQueue *uiQueue_ = nullptr;
        StreamingConfig streamingConfig_;
        JobCompleteCallback jobCompleteCallback_;
    };

} // namespace samvad

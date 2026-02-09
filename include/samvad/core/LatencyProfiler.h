// ============================================================================
// SAMVAD — Latency Profiler
// High-resolution latency measurement for every detection cycle
// ============================================================================
#pragma once

#include <chrono>
#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <cstdint>
#include <fstream>
#include <functional>

namespace samvad
{

    /// Single latency measurement record
    struct LatencyRecord
    {
        uint64_t frameId = 0;
        double latencyMs = 0.0;
        double timestampMs = 0.0; // Time since profiler start
        const char *label = "";   // e.g. "western", "indian", "total"
    };

    /// Latency statistics summary
    struct LatencyStats
    {
        double avgMs = 0.0;
        double medianMs = 0.0;
        double p95Ms = 0.0; // 95th percentile
        double p99Ms = 0.0; // 99th percentile
        double maxMs = 0.0;
        double minMs = 1e9;
        uint64_t totalSamples = 0;
        uint64_t overshoots = 0; // Count of cycles > targetMs
        double targetMs = 5.0;

        /// Calculate pass rate (% of cycles under target)
        [[nodiscard]] double passRate() const
        {
            if (totalSamples == 0)
                return 0.0;
            return 100.0 * (1.0 - static_cast<double>(overshoots) / static_cast<double>(totalSamples));
        }
    };

    /// Threshold breach callback: (record, stats)
    using LatencyAlertCallback = std::function<void(const LatencyRecord &, const LatencyStats &)>;

    /// High-resolution latency profiler for detection cycles.
    /// Thread-safe. Records every cycle and computes running statistics.
    class LatencyProfiler
    {
    public:
        using Clock = std::chrono::high_resolution_clock;
        using TimePoint = Clock::time_point;

        /// Create profiler with a target latency threshold.
        explicit LatencyProfiler(double targetLatencyMs = 5.0);
        ~LatencyProfiler();

        // Non-copyable
        LatencyProfiler(const LatencyProfiler &) = delete;
        LatencyProfiler &operator=(const LatencyProfiler &) = delete;

        /// Start a new measurement cycle. Returns the start time point.
        [[nodiscard]] TimePoint beginCycle() const;

        /// End a measurement cycle and record the latency.
        void endCycle(TimePoint startTime, uint64_t frameId, const char *label = "total");

        /// Record a latency value directly (in ms).
        void record(double latencyMs, uint64_t frameId, const char *label = "total");

        /// Get current statistics.
        [[nodiscard]] LatencyStats getStats(const char *label = "total") const;

        /// Get all statistics labels.
        [[nodiscard]] std::vector<std::string> getLabels() const;

        /// Get last N records.
        [[nodiscard]] std::vector<LatencyRecord> getRecentRecords(
            size_t count = 100, const char *label = "total") const;

        /// Reset all statistics.
        void reset();

        /// Set alert callback for when latency exceeds target.
        void setAlertCallback(LatencyAlertCallback callback);

        /// Enable/disable logging to file.
        void enableFileLogging(const std::string &filePath);
        void disableFileLogging();

        /// Get target latency.
        [[nodiscard]] double getTargetLatencyMs() const { return targetMs_; }

        /// Set target latency.
        void setTargetLatencyMs(double targetMs) { targetMs_ = targetMs; }

        /// Print a formatted report to stdout.
        void printReport() const;

    private:
        void updateStats(const LatencyRecord &record);
        void writeToLog(const LatencyRecord &record);

        double targetMs_;
        TimePoint startTime_;

        // Per-label statistics and records
        struct LabelData
        {
            LatencyStats stats;
            std::vector<double> allLatencies; // For percentile calculation
            std::vector<LatencyRecord> recentRecords;
            static constexpr size_t MAX_RECENT = 10000;
        };

        mutable std::mutex mutex_;
        std::unordered_map<std::string, LabelData> labelData_;
        LatencyAlertCallback alertCallback_;

        // File logging
        std::unique_ptr<std::ofstream> logFile_;
        bool fileLoggingEnabled_ = false;
    };

    /// RAII helper: automatically records latency from construction to destruction.
    class ScopedLatencyMeasure
    {
    public:
        ScopedLatencyMeasure(LatencyProfiler &profiler, uint64_t frameId, const char *label = "total")
            : profiler_(profiler), frameId_(frameId), label_(label),
              startTime_(profiler.beginCycle())
        {
        }

        ~ScopedLatencyMeasure()
        {
            profiler_.endCycle(startTime_, frameId_, label_);
        }

        // Non-copyable, non-movable
        ScopedLatencyMeasure(const ScopedLatencyMeasure &) = delete;
        ScopedLatencyMeasure &operator=(const ScopedLatencyMeasure &) = delete;

    private:
        LatencyProfiler &profiler_;
        uint64_t frameId_;
        const char *label_;
        LatencyProfiler::TimePoint startTime_;
    };

} // namespace samvad

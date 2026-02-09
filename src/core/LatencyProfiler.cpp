// ============================================================================
// SAMVAD — LatencyProfiler.cpp
// High-resolution latency measurement and reporting
// ============================================================================
#include "samvad/core/LatencyProfiler.h"

#include <algorithm>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <numeric>
#include <sstream>
#include <unordered_map>

namespace samvad
{

    LatencyProfiler::LatencyProfiler(double targetLatencyMs)
        : targetMs_(targetLatencyMs), startTime_(Clock::now())
    {
    }

    LatencyProfiler::~LatencyProfiler()
    {
        disableFileLogging();
    }

    LatencyProfiler::TimePoint LatencyProfiler::beginCycle() const
    {
        return Clock::now();
    }

    void LatencyProfiler::endCycle(TimePoint startTime, uint64_t frameId, const char *label)
    {
        auto endTime = Clock::now();
        double latencyMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
        record(latencyMs, frameId, label);
    }

    void LatencyProfiler::record(double latencyMs, uint64_t frameId, const char *label)
    {
        double timestampMs = std::chrono::duration<double, std::milli>(
                                 Clock::now() - startTime_)
                                 .count();

        LatencyRecord record;
        record.frameId = frameId;
        record.latencyMs = latencyMs;
        record.timestampMs = timestampMs;
        record.label = label;

        {
            std::lock_guard<std::mutex> lock(mutex_);
            updateStats(record);
            writeToLog(record);
        }

        // Check threshold and alert
        if (latencyMs > targetMs_ && alertCallback_)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto it = labelData_.find(label);
            if (it != labelData_.end())
            {
                alertCallback_(record, it->second.stats);
            }
        }
    }

    LatencyStats LatencyProfiler::getStats(const char *label) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = labelData_.find(label);
        if (it == labelData_.end())
        {
            return {};
        }

        // Calculate percentiles from sorted data
        auto stats = it->second.stats;
        auto sorted = it->second.allLatencies;
        if (!sorted.empty())
        {
            std::sort(sorted.begin(), sorted.end());
            size_t n = sorted.size();

            stats.medianMs = sorted[n / 2];
            stats.p95Ms = sorted[static_cast<size_t>(n * 0.95)];
            stats.p99Ms = sorted[static_cast<size_t>(n * 0.99)];
        }

        return stats;
    }

    std::vector<std::string> LatencyProfiler::getLabels() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> labels;
        labels.reserve(labelData_.size());
        for (const auto &[key, _] : labelData_)
        {
            labels.push_back(key);
        }
        return labels;
    }

    std::vector<LatencyRecord> LatencyProfiler::getRecentRecords(
        size_t count, const char *label) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = labelData_.find(label);
        if (it == labelData_.end())
        {
            return {};
        }

        const auto &records = it->second.recentRecords;
        if (count >= records.size())
        {
            return records;
        }

        return std::vector<LatencyRecord>(
            records.end() - static_cast<ptrdiff_t>(count),
            records.end());
    }

    void LatencyProfiler::reset()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        labelData_.clear();
        startTime_ = Clock::now();
    }

    void LatencyProfiler::setAlertCallback(LatencyAlertCallback callback)
    {
        alertCallback_ = std::move(callback);
    }

    void LatencyProfiler::enableFileLogging(const std::string &filePath)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        logFile_ = std::make_unique<std::ofstream>(filePath, std::ios::out | std::ios::trunc);
        if (logFile_->is_open())
        {
            fileLoggingEnabled_ = true;
            *logFile_ << "frame_id,label,latency_ms,timestamp_ms\n";
        }
    }

    void LatencyProfiler::disableFileLogging()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        fileLoggingEnabled_ = false;
        if (logFile_)
        {
            logFile_->close();
            logFile_.reset();
        }
    }

    void LatencyProfiler::printReport() const
    {
        std::lock_guard<std::mutex> lock(mutex_);

        std::cout << "\n╔══════════════════════════════════════════════════╗\n";
        std::cout << "║        SAMVAD Latency Profile Report             ║\n";
        std::cout << "╠══════════════════════════════════════════════════╣\n";
        std::cout << "║  Target: " << std::fixed << std::setprecision(1)
                  << targetMs_ << "ms                                     ║\n";
        std::cout << "╠══════════════════════════════════════════════════╣\n";

        for (const auto &[label, data] : labelData_)
        {
            auto sorted = data.allLatencies;
            LatencyStats stats = data.stats;
            if (!sorted.empty())
            {
                std::sort(sorted.begin(), sorted.end());
                size_t n = sorted.size();
                stats.medianMs = sorted[n / 2];
                stats.p95Ms = sorted[static_cast<size_t>(n * 0.95)];
                stats.p99Ms = sorted[static_cast<size_t>(n * 0.99)];
            }

            std::cout << "║  [" << label << "]" << std::string(20 - label.size(), ' ') << "                         ║\n";
            std::cout << "║    Samples:  " << std::setw(8) << stats.totalSamples << "                          ║\n";
            std::cout << "║    Avg:      " << std::setw(8) << std::fixed << std::setprecision(3)
                      << stats.avgMs << " ms                       ║\n";
            std::cout << "║    Median:   " << std::setw(8) << stats.medianMs << " ms                       ║\n";
            std::cout << "║    P95:      " << std::setw(8) << stats.p95Ms << " ms                       ║\n";
            std::cout << "║    P99:      " << std::setw(8) << stats.p99Ms << " ms                       ║\n";
            std::cout << "║    Max:      " << std::setw(8) << stats.maxMs << " ms                       ║\n";
            std::cout << "║    Min:      " << std::setw(8) << stats.minMs << " ms                       ║\n";
            std::cout << "║    Overshoot:" << std::setw(8) << stats.overshoots
                      << " (" << std::setprecision(1) << (100.0 - stats.passRate()) << "%)              ║\n";
            std::cout << "║    Pass rate:" << std::setw(7) << std::setprecision(2)
                      << stats.passRate() << "%                        ║\n";
            std::cout << "╠──────────────────────────────────────────────────╣\n";
        }
        std::cout << "╚══════════════════════════════════════════════════╝\n\n";
    }

    // ---- Private helpers ----

    void LatencyProfiler::updateStats(const LatencyRecord &record)
    {
        auto &data = labelData_[record.label];
        auto &stats = data.stats;

        stats.totalSamples++;

        // Running average (EMA with alpha = 1/N for small N, then fixed alpha)
        if (stats.totalSamples == 1)
        {
            stats.avgMs = record.latencyMs;
        }
        else
        {
            double alpha = std::min(0.01, 1.0 / stats.totalSamples);
            stats.avgMs = stats.avgMs * (1.0 - alpha) + record.latencyMs * alpha;
        }

        if (record.latencyMs > stats.maxMs)
            stats.maxMs = record.latencyMs;
        if (record.latencyMs < stats.minMs)
            stats.minMs = record.latencyMs;

        stats.targetMs = targetMs_;
        if (record.latencyMs > targetMs_)
        {
            stats.overshoots++;
        }

        // Store for percentile calculations (cap memory usage)
        if (data.allLatencies.size() < 1000000) // Max 1M samples
        {
            data.allLatencies.push_back(record.latencyMs);
        }

        // Store recent records (circular)
        data.recentRecords.push_back(record);
        if (data.recentRecords.size() > LabelData::MAX_RECENT)
        {
            data.recentRecords.erase(data.recentRecords.begin());
        }
    }

    void LatencyProfiler::writeToLog(const LatencyRecord &record)
    {
        if (!fileLoggingEnabled_ || !logFile_ || !logFile_->is_open())
            return;

        *logFile_ << record.frameId << ","
                  << record.label << ","
                  << std::fixed << std::setprecision(4) << record.latencyMs << ","
                  << std::setprecision(2) << record.timestampMs << "\n";

        // Flush periodically (every 100 records)
        if (record.frameId % 100 == 0)
        {
            logFile_->flush();
        }
    }

} // namespace samvad

// ============================================================================
// SAMVAD — TemporalBuffer.cpp
// Anti-flicker engine: 200ms sliding window with consensus voting
// ============================================================================
#include "samvad/core/TemporalBuffer.h"
#include <algorithm>

namespace samvad
{

    TemporalBuffer::TemporalBuffer(TemporalBufferConfig config)
        : config_(std::move(config))
    {
    }

    void TemporalBuffer::pushSnapshot(const NoteSnapshot &snapshot)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        snapshots_.push_back(snapshot);
        pruneOldSnapshots(snapshot.timestamp);
    }

    std::optional<Chord> TemporalBuffer::getStableChord() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return stableChord_;
    }

    void TemporalBuffer::update(const Chord &latestDetection)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        rawDetection_ = latestDetection;

        // Add to recent detections window
        recentDetections_.push_back(latestDetection);

        // Keep only detections within the window
        double windowSec = config_.windowSizeMs / 1000.0;
        while (recentDetections_.size() > 1)
        {
            double oldest = recentDetections_.front().timestamp;
            double newest = recentDetections_.back().timestamp;
            if ((newest - oldest) > windowSec)
            {
                recentDetections_.pop_front();
            }
            else
            {
                break;
            }
        }

        // Consensus voting: find the most frequent chord in the window
        // Group by (root, quality) and count occurrences
        struct ChordKey
        {
            PitchClass root;
            ChordQuality quality;
            bool operator==(const ChordKey &o) const
            {
                return root == o.root && quality == o.quality;
            }
        };

        struct ChordVote
        {
            ChordKey key;
            int count = 0;
            float maxConfidence = 0.0f;
            Chord bestChord;
            double lastTimestamp = 0.0; // timestamp of the most-recent detection for this chord
        };

        std::vector<ChordVote> votes;
        for (const auto &det : recentDetections_)
        {
            ChordKey key{det.root, det.quality};
            auto it = std::find_if(votes.begin(), votes.end(),
                                   [&key](const ChordVote &v)
                                   { return v.key == key; });
            if (it != votes.end())
            {
                it->count++;
                if (det.confidence > it->maxConfidence)
                {
                    it->maxConfidence = det.confidence;
                    it->bestChord = det;
                }
                if (det.timestamp > it->lastTimestamp)
                    it->lastTimestamp = det.timestamp;
            }
            else
            {
                votes.push_back({key, 1, det.confidence, det, det.timestamp});
            }
        }

        if (votes.empty())
        {
            return;
        }

        // Find the winner
        auto winner = std::max_element(votes.begin(), votes.end(),
                                       [](const ChordVote &a, const ChordVote &b)
                                       {
                                           if (a.count != b.count)
                                               return a.count < b.count;
                                           if (a.maxConfidence != b.maxConfidence)
                                               return a.maxConfidence < b.maxConfidence;
                                           // Tiebreak: prefer the most recently seen chord
                                           return a.lastTimestamp < b.lastTimestamp;
                                       });

        // Check stability criteria
        bool meetsConsensus = winner->count >= config_.minConsensusCount;
        bool meetsConfidence = winner->maxConfidence >= config_.stabilityThreshold;

        if (meetsConsensus && meetsConfidence)
        {
            // Only update if different from current stable chord
            if (!stableChord_.has_value() ||
                stableChord_->root != winner->bestChord.root ||
                stableChord_->quality != winner->bestChord.quality)
            {
                // Track flicker: chord change means potential flicker
                if (stableChord_.has_value())
                {
                    flickerCount_++;
                }
                wasRetroCorrected_ = false;
                retroCorrectedChord_.reset();
                stableChord_ = winner->bestChord;
            }
            else
            {
                // Same chord — update confidence to latest
                stableChord_->confidence = winner->maxConfidence;
            }
        }
    }

    std::optional<Chord> TemporalBuffer::getRawDetection() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return rawDetection_;
    }

    size_t TemporalBuffer::snapshotCount() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return snapshots_.size();
    }

    size_t TemporalBuffer::detectionCount() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return recentDetections_.size();
    }

    size_t TemporalBuffer::flickerCount() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return flickerCount_;
    }

    void TemporalBuffer::retroCorrect(const Chord &correctedChord, double correctionWindowMs)
    {
        std::lock_guard<std::mutex> lock(mutex_);

        // Only retro-correct if we have a stable chord and the correction arrives
        // within the correction window of the last detection
        if (!stableChord_.has_value() || recentDetections_.empty())
            return;

        double lastDetectionTime = recentDetections_.back().timestamp;
        double stableTime = stableChord_->timestamp;
        double deltaMs = (lastDetectionTime - stableTime) * 1000.0;

        if (deltaMs <= correctionWindowMs)
        {
            // The new detection arrived within the correction window.
            // Retro-correct: replace the stable chord with the corrected one.
            // Example: Cmaj → Am7/C (when A note arrives within 100ms of C-E-G)
            stableChord_ = correctedChord;
            retroCorrectedChord_ = correctedChord; // Store what we corrected TO
            wasRetroCorrected_ = true;

            // Also update the last detection in the window
            if (!recentDetections_.empty())
            {
                recentDetections_.back() = correctedChord;
            }
        }
    }

    std::optional<Chord> TemporalBuffer::getRetroCorrectedChord() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return retroCorrectedChord_;
    }

    bool TemporalBuffer::wasRetroCorrected() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return wasRetroCorrected_;
    }

    void TemporalBuffer::reset()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        snapshots_.clear();
        recentDetections_.clear();
        stableChord_.reset();
        rawDetection_.reset();
        retroCorrectedChord_.reset();
        wasRetroCorrected_ = false;
        flickerCount_ = 0;
        lastUpdateTime_ = 0.0;
    }

    void TemporalBuffer::setConfig(const TemporalBufferConfig &config)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        config_ = config;
    }

    const TemporalBufferConfig &TemporalBuffer::getConfig() const
    {
        // No lock needed if config_ is only modified when not running
        return config_;
    }

    void TemporalBuffer::pruneOldSnapshots(double currentTime)
    {
        double windowSec = (config_.windowSizeMs + config_.lookAheadMs) / 1000.0;
        while (!snapshots_.empty())
        {
            if ((currentTime - snapshots_.front().timestamp) > windowSec)
            {
                snapshots_.pop_front();
            }
            else
            {
                break;
            }
        }
    }

} // namespace samvad

// ============================================================================
// SAMVAD — Temporal Buffer (Anti-Flicker Engine)
// 200ms sliding window with 50ms look-ahead for stable detection
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <deque>
#include <chrono>
#include <mutex>
#include <optional>

namespace samvad
{

    /// Configuration for the temporal stability engine
    struct TemporalBufferConfig
    {
        double windowSizeMs = 200.0;     // Sliding window duration
        double lookAheadMs = 50.0;       // Look-ahead for harmonic intent
        double updateRateMs = 10.0;      // How often we re-evaluate
        float stabilityThreshold = 0.6f; // Min confidence to display
        int minConsensusCount = 2;       // Min times a chord must appear to be stable
    };

    /// Timestamped snapshot of active notes
    struct NoteSnapshot
    {
        PitchClassSet pitchClasses;
        ActiveNoteState noteState;
        double timestamp = 0.0; // seconds
    };

    /// Temporal Stability Engine: prevents flickering by analyzing a sliding window
    /// of note events and only outputting stable, confident detections.
    /// Supports retro-corrective display logic: refines results visually
    /// after full context arrives (e.g., C-E-G followed by A → Am7/C immediately).
    class TemporalBuffer
    {
    public:
        explicit TemporalBuffer(TemporalBufferConfig config = {});

        /// Push a new note state snapshot into the buffer.
        void pushSnapshot(const NoteSnapshot &snapshot);

        /// Get the current stable chord detection (may return nullopt if unstable).
        [[nodiscard]] std::optional<Chord> getStableChord() const;

        /// Force update the detection state. Called by the processing thread.
        void update(const Chord &latestDetection);

        /// Retro-corrective update: re-evaluate the last stable chord given new context.
        /// Call this when additional notes arrive shortly after a chord was detected.
        /// Example: C-E-G (Cmaj) followed quickly by A → should become Am7/C, not flash Cmaj.
        void retroCorrect(const Chord &correctedChord, double correctionWindowMs = 100.0);

        /// Get the retro-corrected chord (if a correction happened recently).
        [[nodiscard]] std::optional<Chord> getRetroCorrectedChord() const;

        /// Was the last stable chord retro-corrected?
        [[nodiscard]] bool wasRetroCorrected() const;

        /// Get the most recent raw detection (before stability filtering).
        [[nodiscard]] std::optional<Chord> getRawDetection() const;

        /// Get number of snapshots currently in the buffer.
        [[nodiscard]] size_t snapshotCount() const;

        /// Get number of detections in the window.
        [[nodiscard]] size_t detectionCount() const;

        /// Get the flicker count (number of chord changes within the window).
        [[nodiscard]] size_t flickerCount() const;

        /// Clear all history.
        void reset();

        /// Update configuration.
        void setConfig(const TemporalBufferConfig &config);
        [[nodiscard]] const TemporalBufferConfig &getConfig() const;

    private:
        void pruneOldSnapshots(double currentTime);
        void evaluateConsensus();

        TemporalBufferConfig config_;
        std::deque<NoteSnapshot> snapshots_;
        std::deque<Chord> recentDetections_;
        std::optional<Chord> stableChord_;
        std::optional<Chord> rawDetection_;
        std::optional<Chord> retroCorrectedChord_;
        bool wasRetroCorrected_ = false;
        size_t flickerCount_ = 0;
        mutable std::mutex mutex_;
        double lastUpdateTime_ = 0.0;
    };

} // namespace samvad

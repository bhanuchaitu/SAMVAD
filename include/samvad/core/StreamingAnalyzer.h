// ============================================================================
// SAMVAD — Streaming File Analyzer
// Process large files in configurable chunks (default 10 seconds)
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <string>
#include <vector>
#include <functional>
#include <atomic>
#include <memory>
#include <chrono>

namespace samvad
{

    /// Configuration for streaming analysis
    struct StreamingConfig
    {
        double chunkDurationSec = 10.0; // Seconds per chunk
        double overlapSec = 0.5;        // Overlap between chunks for continuity
        size_t maxConcurrentChunks = 1; // Parallelism level
        bool enableProgressCallback = true;
    };

    /// Represents a single chunk of analyzed data
    struct AnalysisChunk
    {
        size_t chunkIndex = 0;
        double startTimeSec = 0.0;
        double endTimeSec = 0.0;
        std::vector<NoteEvent> events;
        std::vector<Chord> detectedChords;
        bool isComplete = false;
    };

    /// Progress callback: (chunksProcessed, totalChunks, elapsedMs)
    using StreamingProgressCallback =
        std::function<void(size_t chunksProcessed, size_t totalChunks, double elapsedMs)>;

    /// Chunk result callback: called when a chunk is fully analyzed
    using ChunkResultCallback = std::function<void(const AnalysisChunk &chunk)>;

    /// Streaming file analyzer: processes MIDI/audio files in chunks
    /// to avoid loading entire files into memory.
    class StreamingAnalyzer
    {
    public:
        explicit StreamingAnalyzer(StreamingConfig config = {});
        ~StreamingAnalyzer();

        // Non-copyable
        StreamingAnalyzer(const StreamingAnalyzer &) = delete;
        StreamingAnalyzer &operator=(const StreamingAnalyzer &) = delete;

        /// Analyze a MIDI file in streaming chunks.
        /// Returns all detected chords across the entire file.
        [[nodiscard]] std::vector<Chord> analyzeMidiFile(const std::string &filePath);

        /// Start async streaming analysis. Results delivered via callback.
        void startAsync(const std::string &filePath,
                        ChunkResultCallback onChunkComplete);

        /// Pause/resume async analysis.
        void pause();
        void resume();

        /// Cancel async analysis.
        void cancel();

        /// Is analysis currently running?
        [[nodiscard]] bool isRunning() const;

        /// Is analysis paused?
        [[nodiscard]] bool isPaused() const;

        /// Get progress (0.0 to 1.0).
        [[nodiscard]] float progress() const;

        /// Set progress callback.
        void setProgressCallback(StreamingProgressCallback callback);

        /// Update configuration.
        void setConfig(const StreamingConfig &config);
        [[nodiscard]] const StreamingConfig &getConfig() const;

    private:
        /// Parse MIDI events from a byte range (chunk of mmap'd file).
        std::vector<NoteEvent> parseMidiChunk(const uint8_t *data, size_t size,
                                              double startTimeSec);

        /// Analyze a single chunk of note events.
        AnalysisChunk analyzeChunk(const std::vector<NoteEvent> &events,
                                   size_t chunkIndex,
                                   double startTime, double endTime);

        StreamingConfig config_;
        StreamingProgressCallback progressCallback_;
        std::atomic<bool> running_{false};
        std::atomic<bool> paused_{false};
        std::atomic<bool> cancelled_{false};
        std::atomic<float> progress_{0.0f};
    };

} // namespace samvad

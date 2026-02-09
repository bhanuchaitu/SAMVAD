// ============================================================================
// SAMVAD — UI Message Queue
// Thread-safe message passing for UI updates (no direct shared state)
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <variant>
#include <string>
#include <functional>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>
#include <chrono>

namespace samvad
{

    // ========================================================================
    // UI Message Types — all messages from processing threads to UI
    // ========================================================================

    /// Chord detection update
    struct UIChordUpdate
    {
        Chord chord;
        float confidence = 0.0f;
        double latencyMs = 0.0;
    };

    /// Raga detection update
    struct UIRagaUpdate
    {
        RagaDetectionResult result;
    };

    /// Active notes changed
    struct UINotesUpdate
    {
        ActiveNoteState noteState;
        PitchClassSet pitchClasses;
        uint8_t lowestNote = 0;
        uint8_t highestNote = 0;
    };

    /// Latency stats update
    struct UILatencyUpdate
    {
        double avgMs = 0.0;
        double maxMs = 0.0;
        double p95Ms = 0.0;
        uint64_t frameId = 0;
    };

    /// Status message (info, warning, error)
    struct UIStatusMessage
    {
        enum class Level
        {
            Info,
            Warning,
            Error
        };
        Level level = Level::Info;
        std::string message;
    };

    /// File analysis progress
    struct UIProgressUpdate
    {
        float progress = 0.0f; // 0.0 - 1.0
        size_t chunksProcessed = 0;
        size_t totalChunks = 0;
        double elapsedMs = 0.0;
        std::string description;
    };

    /// MIDI device status
    struct UIMidiStatus
    {
        bool connected = false;
        std::string deviceName;
    };

    /// Confidence meter data
    struct UIConfidenceUpdate
    {
        float westernConfidence = 0.0f;
        float indianConfidence = 0.0f;
        bool isStable = false;
    };

    // ========================================================================
    // UIMessage — variant containing any message type
    // ========================================================================

    using UIMessage = std::variant<
        UIChordUpdate,
        UIRagaUpdate,
        UINotesUpdate,
        UILatencyUpdate,
        UIStatusMessage,
        UIProgressUpdate,
        UIMidiStatus,
        UIConfidenceUpdate>;

    // ========================================================================
    // UIMessageQueue — thread-safe queue for UI messages
    // ========================================================================

    /// Thread-safe message queue for decoupled UI updates.
    /// Processing threads push messages; UI thread pops and renders.
    /// No direct shared state — all communication via messages.
    class UIMessageQueue
    {
    public:
        explicit UIMessageQueue(size_t maxSize = 4096);
        ~UIMessageQueue() = default;

        // Non-copyable
        UIMessageQueue(const UIMessageQueue &) = delete;
        UIMessageQueue &operator=(const UIMessageQueue &) = delete;

        /// Push a message (non-blocking). Drops message if queue full.
        /// Returns true if message was enqueued.
        bool push(UIMessage message);

        /// Pop a message (non-blocking). Returns nullopt if empty.
        [[nodiscard]] std::optional<UIMessage> tryPop();

        /// Pop a message (blocking with timeout). Returns nullopt on timeout.
        [[nodiscard]] std::optional<UIMessage> popWait(
            std::chrono::milliseconds timeout = std::chrono::milliseconds(16));

        /// Drain all pending messages into a vector.
        [[nodiscard]] std::vector<UIMessage> drainAll();

        /// Drain up to maxCount messages.
        [[nodiscard]] std::vector<UIMessage> drain(size_t maxCount);

        /// Number of pending messages.
        [[nodiscard]] size_t size() const;

        /// Is the queue empty?
        [[nodiscard]] bool empty() const;

        /// Clear all pending messages.
        void clear();

        /// Get number of dropped messages (queue was full).
        [[nodiscard]] uint64_t droppedCount() const;

    private:
        std::queue<UIMessage> queue_;
        mutable std::mutex mutex_;
        std::condition_variable cv_;
        size_t maxSize_;
        uint64_t dropped_ = 0;
    };

} // namespace samvad

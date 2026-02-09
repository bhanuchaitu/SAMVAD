// ============================================================================
// SAMVAD — UI Renderer (Thread 4 skeleton)
// Display updates at 60fps, confidence meters, user interactions
// ============================================================================
#pragma once

#include "samvad/core/UIMessageQueue.h"
#include "samvad/common/MusicTypes.h"

#include <atomic>
#include <thread>
#include <functional>
#include <string>
#include <chrono>

namespace samvad
{

    /// Display data snapshot for the UI layer to render
    struct UIDisplayState
    {
        // Current chord display
        Chord currentChord;
        bool chordValid = false;

        // Current raga display
        RagaDetectionResult currentRaga;
        bool ragaValid = false;

        // Confidence meters
        float westernConfidence = 0.0f;
        float indianConfidence = 0.0f;
        bool isStable = false;

        // Active notes visualization
        ActiveNoteState activeNotes;

        // Status
        std::string statusMessage;
        bool midiConnected = false;
        std::string midiDeviceName;

        // Performance
        double latencyMs = 0.0;
        double avgLatencyMs = 0.0;
        uint64_t frameId = 0;

        // File analysis progress
        float analysisProgress = 0.0f;
        bool isAnalyzing = false;
    };

    /// Callback for rendering a frame at 60fps
    using RenderCallback = std::function<void(const UIDisplayState &, double frameDeltaMs)>;

    /// Callback for user input events
    using UserInputCallback = std::function<void(const std::string &command, const std::string &arg)>;

    /// Thread 4 — UI Renderer
    /// Runs at 60fps, consumes UIMessages, maintains display state,
    /// and invokes render callback every frame.
    class UIRenderer
    {
    public:
        UIRenderer();
        ~UIRenderer();

        // Non-copyable
        UIRenderer(const UIRenderer &) = delete;
        UIRenderer &operator=(const UIRenderer &) = delete;

        /// Initialize with a message queue.
        void initialize(UIMessageQueue *messageQueue);

        /// Start the UI rendering thread (60fps loop).
        void start();

        /// Stop the UI rendering thread.
        void stop();

        /// Is the renderer running?
        [[nodiscard]] bool isRunning() const;

        /// Set the render callback (called every frame at 60fps).
        void setRenderCallback(RenderCallback callback);

        /// Set user input callback.
        void setInputCallback(UserInputCallback callback);

        /// Get the current display state (thread-safe snapshot).
        [[nodiscard]] UIDisplayState getDisplayState() const;

        /// Get current FPS.
        [[nodiscard]] double getCurrentFPS() const;

        /// Get frame time in ms (target: 16.67ms).
        [[nodiscard]] double getFrameTimeMs() const;

    private:
        void renderLoop();
        void processMessages();
        void handleMessage(const UIMessage &message);

        UIMessageQueue *messageQueue_ = nullptr;

        // Display state (updated by message processing)
        UIDisplayState displayState_;
        mutable std::mutex stateMutex_;

        // Callbacks
        RenderCallback renderCallback_;
        UserInputCallback inputCallback_;

        // Thread management
        std::thread renderThread_;
        std::atomic<bool> running_{false};

        // Frame timing
        std::atomic<double> currentFPS_{0.0};
        std::atomic<double> frameTimeMs_{0.0};

        // Frame timing constants
        static constexpr double TARGET_FPS = 60.0;
        static constexpr double FRAME_BUDGET_MS = 1000.0 / TARGET_FPS; // 16.67ms
    };

} // namespace samvad

// ============================================================================
// SAMVAD — UIRenderer.cpp
// Thread 4: 60fps rendering loop with message-driven state updates
// ============================================================================
#include "samvad/core/UIRenderer.h"

#include <chrono>
#include <algorithm>

namespace samvad
{

    UIRenderer::UIRenderer() = default;

    UIRenderer::~UIRenderer()
    {
        stop();
    }

    void UIRenderer::initialize(UIMessageQueue *messageQueue)
    {
        messageQueue_ = messageQueue;
    }

    void UIRenderer::start()
    {
        if (running_ || !messageQueue_)
            return;
        running_ = true;
        renderThread_ = std::thread([this]
                                    { renderLoop(); });
    }

    void UIRenderer::stop()
    {
        if (!running_)
            return;
        running_ = false;
        if (renderThread_.joinable())
            renderThread_.join();
    }

    bool UIRenderer::isRunning() const { return running_; }

    void UIRenderer::setRenderCallback(RenderCallback callback)
    {
        renderCallback_ = std::move(callback);
    }

    void UIRenderer::setInputCallback(UserInputCallback callback)
    {
        inputCallback_ = std::move(callback);
    }

    UIDisplayState UIRenderer::getDisplayState() const
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return displayState_;
    }

    double UIRenderer::getCurrentFPS() const { return currentFPS_; }
    double UIRenderer::getFrameTimeMs() const { return frameTimeMs_; }

    // ---- Private ----

    void UIRenderer::renderLoop()
    {
        using Clock = std::chrono::high_resolution_clock;

        auto lastFrameTime = Clock::now();
        double fpsAccumulator = 0.0;
        int fpsFrameCount = 0;

        while (running_)
        {
            auto frameStart = Clock::now();

            // 1. Process all pending messages (update display state)
            processMessages();

            // 2. Invoke render callback with current state
            if (renderCallback_)
            {
                double deltaMs = std::chrono::duration<double, std::milli>(
                                     frameStart - lastFrameTime)
                                     .count();

                UIDisplayState state;
                {
                    std::lock_guard<std::mutex> lock(stateMutex_);
                    state = displayState_;
                }
                renderCallback_(state, deltaMs);
            }

            lastFrameTime = frameStart;

            // 3. Calculate frame time and FPS
            auto frameEnd = Clock::now();
            double frameMs = std::chrono::duration<double, std::milli>(
                                 frameEnd - frameStart)
                                 .count();
            frameTimeMs_ = frameMs;

            fpsAccumulator += frameMs;
            fpsFrameCount++;
            if (fpsAccumulator >= 1000.0) // Update FPS every second
            {
                currentFPS_ = fpsFrameCount * 1000.0 / fpsAccumulator;
                fpsAccumulator = 0.0;
                fpsFrameCount = 0;
            }

            // 4. Sleep to maintain 60fps (dirty-rect rendering saves time)
            double remainingMs = FRAME_BUDGET_MS - frameMs;
            if (remainingMs > 1.0)
            {
                std::this_thread::sleep_for(
                    std::chrono::microseconds(static_cast<int64_t>((remainingMs - 0.5) * 1000)));
            }
        }
    }

    void UIRenderer::processMessages()
    {
        if (!messageQueue_)
            return;

        // Drain all pending messages (non-blocking)
        auto messages = messageQueue_->drainAll();

        for (const auto &msg : messages)
        {
            handleMessage(msg);
        }
    }

    void UIRenderer::handleMessage(const UIMessage &message)
    {
        std::lock_guard<std::mutex> lock(stateMutex_);

        std::visit([this](auto &&msg)
                   {
            using T = std::decay_t<decltype(msg)>;

            if constexpr (std::is_same_v<T, UIChordUpdate>)
            {
                displayState_.currentChord = msg.chord;
                displayState_.chordValid = msg.chord.isValid();
                displayState_.westernConfidence = msg.confidence;
                displayState_.latencyMs = msg.latencyMs;
            }
            else if constexpr (std::is_same_v<T, UIRagaUpdate>)
            {
                displayState_.currentRaga = msg.result;
                displayState_.ragaValid = !msg.result.candidates.empty();
                if (!msg.result.candidates.empty())
                {
                    displayState_.indianConfidence = msg.result.candidates[0].confidence;
                }
            }
            else if constexpr (std::is_same_v<T, UINotesUpdate>)
            {
                displayState_.activeNotes = msg.noteState;
            }
            else if constexpr (std::is_same_v<T, UILatencyUpdate>)
            {
                displayState_.avgLatencyMs = msg.avgMs;
                displayState_.latencyMs = msg.maxMs;
                displayState_.frameId = msg.frameId;
            }
            else if constexpr (std::is_same_v<T, UIStatusMessage>)
            {
                displayState_.statusMessage = msg.message;
            }
            else if constexpr (std::is_same_v<T, UIProgressUpdate>)
            {
                displayState_.analysisProgress = msg.progress;
                displayState_.isAnalyzing = msg.progress < 1.0f;
            }
            else if constexpr (std::is_same_v<T, UIMidiStatus>)
            {
                displayState_.midiConnected = msg.connected;
                displayState_.midiDeviceName = msg.deviceName;
            }
            else if constexpr (std::is_same_v<T, UIConfidenceUpdate>)
            {
                displayState_.westernConfidence = msg.westernConfidence;
                displayState_.indianConfidence = msg.indianConfidence;
                displayState_.isStable = msg.isStable;
            } }, message);
    }

} // namespace samvad

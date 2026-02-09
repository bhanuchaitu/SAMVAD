// ============================================================================
// SAMVAD — Engine.cpp
// Main orchestrator: coordinates MIDI input, dual-brain processing,
// temporal buffering, and result output
// ============================================================================
#include "samvad/core/Engine.h"
#include "samvad/western/ChordDetector.h"
#include "samvad/indian/RagaDetector.h"

#include <chrono>

namespace samvad
{

    Engine::Engine() = default;

    Engine::~Engine()
    {
        stop();
    }

    bool Engine::initialize(const EngineConfig &config)
    {
        if (running_)
            return false;

        config_ = config;
        temporalBuffer_.setConfig(config.temporalConfig);

        chordDetector_ = std::make_unique<ChordDetector>();
        if (config.enableIndianBrain)
        {
            RagaDetectorConfig ragaConfig;
            ragaConfig.tonicPitchClass = PitchClass::C; // Will be set from StateManager
            ragaDetector_ = std::make_unique<RagaDetector>(ragaConfig);
        }

        frameCounter_ = 0;
        avgLatencyMs_ = 0.0;
        maxLatencyMs_ = 0.0;

        return true;
    }

    void Engine::start()
    {
        if (running_)
            return;
        running_ = true;

        if (config_.enableWesternBrain)
        {
            westernThread_ = std::thread([this]
                                         { westernBrainLoop(); });
        }
        if (config_.enableIndianBrain && ragaDetector_)
        {
            indianThread_ = std::thread([this]
                                        { indianBrainLoop(); });
        }
    }

    void Engine::stop()
    {
        if (!running_)
            return;
        running_ = false;

        if (westernThread_.joinable())
            westernThread_.join();
        if (indianThread_.joinable())
            indianThread_.join();
    }

    bool Engine::isRunning() const
    {
        return running_;
    }

    void Engine::processNoteEvent(const NoteEvent &event)
    {
        // Update active note state
        {
            std::lock_guard<std::mutex> lock(notesMutex_);
            if (event.isNoteOn && event.velocity > 0)
            {
                activeNotes_.noteOn(event.note, event.velocity);
            }
            else
            {
                activeNotes_.noteOff(event.note);
            }
            activeNotes_.lastEventTime = event.timestamp;
        }

        // Push into lock-free queue for worker threads
        noteEventQueue_.tryPush(event);

        // Also pass to Indian brain for melodic analysis
        if (ragaDetector_)
        {
            ragaDetector_->processNote(event);
        }
    }

    DetectionResult Engine::getLatestResult() const
    {
        std::lock_guard<std::mutex> lock(resultMutex_);
        return latestResult_;
    }

    void Engine::setDetectionCallback(DetectionCallback callback)
    {
        detectionCallback_ = std::move(callback);
    }

    void Engine::setConfig(const EngineConfig &config)
    {
        config_ = config;
        temporalBuffer_.setConfig(config.temporalConfig);
    }

    ActiveNoteState Engine::getActiveNotes() const
    {
        std::lock_guard<std::mutex> lock(notesMutex_);
        return activeNotes_;
    }

    double Engine::getAverageLatencyMs() const
    {
        return avgLatencyMs_.load();
    }

    double Engine::getMaxLatencyMs() const
    {
        return maxLatencyMs_.load();
    }

    const LatencyProfiler &Engine::getLatencyProfiler() const
    {
        return latencyProfiler_;
    }

    LatencyProfiler &Engine::getLatencyProfiler()
    {
        return latencyProfiler_;
    }

    void Engine::setUIMessageQueue(UIMessageQueue *queue)
    {
        uiMessageQueue_ = queue;
    }

    // ----- Worker Thread Loops -----

    void Engine::westernBrainLoop()
    {
        using Clock = std::chrono::high_resolution_clock;

        while (running_)
        {
            ScopedLatencyMeasure measure(latencyProfiler_, "western_brain");
            auto cycleStart = Clock::now();

            // Get current note state
            PitchClassSet pcs;
            uint8_t bassNote = 0;
            {
                std::lock_guard<std::mutex> lock(notesMutex_);
                pcs = activeNotes_.toPitchClassSet();
                bassNote = activeNotes_.lowestNote();
            }

            // Detect chord
            if (pcs.count() >= 2)
            {
                auto bassPC = static_cast<PitchClass>(bassNote % NUM_PITCH_CLASSES);
                Chord detected = chordDetector_->detect(pcs, bassPC);
                detected.timestamp = std::chrono::duration<double>(
                                         cycleStart.time_since_epoch())
                                         .count();

                // Attempt retro-correction before updating temporal buffer
                tryRetroCorrect(detected);

                // Feed to temporal buffer
                temporalBuffer_.update(detected);

                processDetection();
            }

            // Push latency update to UI
            if (uiMessageQueue_)
            {
                auto elapsed_us = std::chrono::duration<double, std::milli>(
                                      Clock::now() - cycleStart)
                                      .count();
                UILatencyUpdate lu;
                lu.currentMs = elapsed_us;
                lu.averageMs = avgLatencyMs_.load();
                lu.maxMs = maxLatencyMs_.load();
                uiMessageQueue_->push(lu);
            }

            // Sleep for ~10ms update cycle
            auto elapsed = Clock::now() - cycleStart;
            auto sleepTime = std::chrono::milliseconds(10) - elapsed;
            if (sleepTime > std::chrono::milliseconds(0))
            {
                std::this_thread::sleep_for(sleepTime);
            }
        }
    }

    void Engine::indianBrainLoop()
    {
        using Clock = std::chrono::high_resolution_clock;

        while (running_)
        {
            ScopedLatencyMeasure measure(latencyProfiler_, "indian_brain");
            auto cycleStart = Clock::now();

            if (ragaDetector_)
            {
                RagaDetectionResult ragaResult = ragaDetector_->detect();

                // Merge raga result into latest DetectionResult
                {
                    std::lock_guard<std::mutex> lock(resultMutex_);
                    latestResult_.raga = ragaResult;
                }

                // Push raga update to UI
                if (uiMessageQueue_ && !ragaResult.topCandidates.empty())
                {
                    UIRagaUpdate ru;
                    ru.ragaName = ragaResult.topCandidates[0].ragaName;
                    ru.confidence = ragaResult.topCandidates[0].confidence;
                    ru.thaat = ragaResult.topCandidates[0].thaat;
                    uiMessageQueue_->push(ru);
                }
            }

            // Sleep for ~10ms update cycle
            auto elapsed = Clock::now() - cycleStart;
            auto sleepTime = std::chrono::milliseconds(10) - elapsed;
            if (sleepTime > std::chrono::milliseconds(0))
            {
                std::this_thread::sleep_for(sleepTime);
            }
        }
    }

    void Engine::processDetection()
    {
        using Clock = std::chrono::high_resolution_clock;
        auto now = Clock::now();

        // Check for retro-corrected chord first
        auto stableChord = temporalBuffer_.wasRetroCorrected()
                               ? std::optional<Chord>(temporalBuffer_.getRetroCorrectedChord())
                               : temporalBuffer_.getStableChord();
        if (!stableChord.has_value())
            return;

        DetectionResult result;
        result.chord = *stableChord;
        result.frameId = ++frameCounter_;
        result.createdAt = now;

        // Compute latency
        double latency = std::chrono::duration<double, std::milli>(
                             now - result.createdAt)
                             .count();
        result.latencyMs = latency;

        // Record in profiler
        latencyProfiler_.record(result.frameId, latency, "detection");

        // Update running stats
        double currentAvg = avgLatencyMs_.load();
        avgLatencyMs_ = currentAvg * 0.95 + latency * 0.05; // EMA
        double currentMax = maxLatencyMs_.load();
        if (latency > currentMax)
            maxLatencyMs_ = latency;

        // Remember for retro-correction
        lastDetectedChord_ = result.chord;
        lastDetectionTime_ = now;

        // Publish result
        {
            std::lock_guard<std::mutex> lock(resultMutex_);
            latestResult_.chord = result.chord;
            latestResult_.frameId = result.frameId;
            latestResult_.latencyMs = result.latencyMs;
            latestResult_.createdAt = result.createdAt;
        }

        // Push chord update to UI
        if (uiMessageQueue_)
        {
            UIChordUpdate cu;
            cu.chordName = result.chord.name;
            cu.confidence = 0.0; // Will be set by confidence system
            cu.isRetroCorrected = temporalBuffer_.wasRetroCorrected();
            uiMessageQueue_->push(cu);
        }

        if (detectionCallback_)
        {
            detectionCallback_(result);
        }
    }

    void Engine::tryRetroCorrect(const Chord &newChord)
    {
        using Clock = std::chrono::high_resolution_clock;
        auto now = Clock::now();

        auto timeSinceLastDetection = std::chrono::duration<double, std::milli>(
                                          now - lastDetectionTime_)
                                          .count();

        // If new chord arrives within 100ms of the last stable chord,
        // attempt retro-correction (e.g. Cmaj → Am7/C as A note arrives late)
        if (timeSinceLastDetection > 0.0 && timeSinceLastDetection < 100.0)
        {
            if (newChord.root != lastDetectedChord_.root ||
                newChord.quality != lastDetectedChord_.quality)
            {
                temporalBuffer_.retroCorrect(newChord);
            }
        }
    }

} // namespace samvad

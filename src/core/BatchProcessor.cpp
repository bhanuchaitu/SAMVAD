// ============================================================================
// SAMVAD — BatchProcessor.cpp
// Thread 5: Background file analysis, ML inference, pausable
// ============================================================================
#include "samvad/core/BatchProcessor.h"
#include "samvad/core/StreamingAnalyzer.h"

#include <chrono>
#include <algorithm>

namespace samvad
{

    BatchProcessor::BatchProcessor() = default;

    BatchProcessor::~BatchProcessor()
    {
        stop();
    }

    void BatchProcessor::initialize(UIMessageQueue *uiQueue)
    {
        uiQueue_ = uiQueue;
    }

    void BatchProcessor::start()
    {
        if (running_)
            return;
        running_ = true;
        processingThread_ = std::thread([this]
                                        { processingLoop(); });
    }

    void BatchProcessor::stop()
    {
        if (!running_)
            return;
        running_ = false;
        queueCV_.notify_all();
        if (processingThread_.joinable())
            processingThread_.join();
    }

    uint64_t BatchProcessor::submitJob(const std::string &filePath,
                                       AnalysisJob::Type type,
                                       int priority)
    {
        AnalysisJob job;
        job.filePath = filePath;
        job.type = type;
        job.priority = priority;
        job.jobId = nextJobId_++;

        {
            std::lock_guard<std::mutex> lock(queueMutex_);
            jobQueue_.push(job);
        }
        queueCV_.notify_one();

        // Notify UI
        if (uiQueue_)
        {
            UIStatusMessage msg;
            msg.level = UIStatusMessage::Level::Info;
            msg.message = "Queued: " + filePath;
            uiQueue_->push(msg);
        }

        return job.jobId;
    }

    void BatchProcessor::cancelJob(uint64_t jobId)
    {
        std::lock_guard<std::mutex> lock(cancelMutex_);
        cancelledJobs_.push_back(jobId);
    }

    void BatchProcessor::cancelAll()
    {
        {
            std::lock_guard<std::mutex> lock(queueMutex_);
            // Clear the queue
            std::priority_queue<AnalysisJob> empty;
            std::swap(jobQueue_, empty);
        }
    }

    void BatchProcessor::pause()
    {
        paused_ = true;
        if (uiQueue_)
        {
            UIStatusMessage msg;
            msg.level = UIStatusMessage::Level::Info;
            msg.message = "Batch processing paused (live priority)";
            uiQueue_->push(msg);
        }
    }

    void BatchProcessor::resume()
    {
        paused_ = false;
        queueCV_.notify_one();
        if (uiQueue_)
        {
            UIStatusMessage msg;
            msg.level = UIStatusMessage::Level::Info;
            msg.message = "Batch processing resumed";
            uiQueue_->push(msg);
        }
    }

    bool BatchProcessor::isPaused() const { return paused_; }
    bool BatchProcessor::isRunning() const { return running_; }

    size_t BatchProcessor::pendingJobCount() const
    {
        std::lock_guard<std::mutex> lock(queueMutex_);
        return jobQueue_.size();
    }

    std::string BatchProcessor::currentJobPath() const
    {
        std::lock_guard<std::mutex> lock(currentJobMutex_);
        return currentJobPath_;
    }

    void BatchProcessor::setJobCompleteCallback(JobCompleteCallback callback)
    {
        jobCompleteCallback_ = std::move(callback);
    }

    void BatchProcessor::setStreamingConfig(const StreamingConfig &config)
    {
        streamingConfig_ = config;
    }

    // ---- Private ----

    void BatchProcessor::processingLoop()
    {
        while (running_)
        {
            // Wait for a job or shutdown
            AnalysisJob job;
            {
                std::unique_lock<std::mutex> lock(queueMutex_);
                queueCV_.wait(lock, [this]
                              { return !running_ || (!jobQueue_.empty() && !paused_); });

                if (!running_)
                    break;
                if (jobQueue_.empty())
                    continue;

                job = jobQueue_.top();
                jobQueue_.pop();
            }

            // Check if cancelled
            {
                std::lock_guard<std::mutex> lock(cancelMutex_);
                auto it = std::find(cancelledJobs_.begin(), cancelledJobs_.end(), job.jobId);
                if (it != cancelledJobs_.end())
                {
                    cancelledJobs_.erase(it);
                    continue;
                }
            }

            // Pause check: yield CPU while paused
            while (paused_ && running_)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            if (!running_)
                break;

            // Update current job
            {
                std::lock_guard<std::mutex> lock(currentJobMutex_);
                currentJobPath_ = job.filePath;
            }

            // Process the job
            auto result = processJob(job);

            // Clear current job
            {
                std::lock_guard<std::mutex> lock(currentJobMutex_);
                currentJobPath_.clear();
            }

            // Deliver result
            if (jobCompleteCallback_)
            {
                jobCompleteCallback_(result);
            }

            // Notify UI
            if (uiQueue_)
            {
                if (result.success)
                {
                    UIStatusMessage msg;
                    msg.level = UIStatusMessage::Level::Info;
                    msg.message = "Completed: " + job.filePath +
                                  " (" + std::to_string(result.chords.size()) + " chords in " +
                                  std::to_string(static_cast<int>(result.analysisTimeSec * 1000)) + "ms)";
                    uiQueue_->push(msg);
                }
                else
                {
                    UIStatusMessage msg;
                    msg.level = UIStatusMessage::Level::Error;
                    msg.message = "Failed: " + job.filePath + " — " + result.errorMessage;
                    uiQueue_->push(msg);
                }
            }
        }
    }

    AnalysisResult BatchProcessor::processJob(const AnalysisJob &job)
    {
        using Clock = std::chrono::high_resolution_clock;
        auto startTime = Clock::now();

        AnalysisResult result;
        result.jobId = job.jobId;
        result.filePath = job.filePath;

        try
        {
            StreamingAnalyzer analyzer(streamingConfig_);

            // Set progress callback to forward to UI
            if (uiQueue_)
            {
                analyzer.setProgressCallback(
                    [this, &job](size_t chunksProcessed, size_t totalChunks, double elapsedMs)
                    {
                        UIProgressUpdate update;
                        update.progress = static_cast<float>(chunksProcessed) /
                                          static_cast<float>(totalChunks);
                        update.chunksProcessed = chunksProcessed;
                        update.totalChunks = totalChunks;
                        update.elapsedMs = elapsedMs;
                        update.description = job.filePath;
                        uiQueue_->push(update);
                    });
            }

            if (job.type == AnalysisJob::Type::MidiFile)
            {
                result.chords = analyzer.analyzeMidiFile(job.filePath);
                result.success = true;
            }
            else
            {
                // Audio file analysis — placeholder for future implementation
                result.success = false;
                result.errorMessage = "Audio file analysis not yet implemented";
            }
        }
        catch (const std::exception &e)
        {
            result.success = false;
            result.errorMessage = e.what();
        }

        auto endTime = Clock::now();
        result.analysisTimeSec = std::chrono::duration<double>(endTime - startTime).count();

        return result;
    }

} // namespace samvad

// ============================================================================
// SAMVAD — ThreadPool.cpp
// Background task execution
// ============================================================================
#include "samvad/core/ThreadPool.h"

namespace samvad
{

    ThreadPool::ThreadPool(size_t numThreads)
    {
        for (size_t i = 0; i < numThreads; ++i)
        {
            workers_.emplace_back([this]
                                  { workerLoop(); });
        }
    }

    ThreadPool::~ThreadPool()
    {
        shutdown();
    }

    void ThreadPool::shutdown()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stop_)
                return;
            stop_ = true;
        }
        cv_.notify_all();
        for (auto &worker : workers_)
        {
            if (worker.joinable())
            {
                worker.join();
            }
        }
    }

    size_t ThreadPool::pendingTasks() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return tasks_.size();
    }

    void ThreadPool::workerLoop()
    {
        while (true)
        {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                cv_.wait(lock, [this]
                         { return stop_ || !tasks_.empty(); });
                if (stop_ && tasks_.empty())
                    return;
                task = std::move(tasks_.front());
                tasks_.pop();
            }
            task();
        }
    }

} // namespace samvad

// ============================================================================
// SAMVAD — Simple Thread Pool
// Lightweight thread pool for background tasks (file processing, etc.)
// ============================================================================
#pragma once

#include <thread>
#include <vector>
#include <queue>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <future>

namespace samvad
{

    /// A minimal thread pool for background tasks.
    class ThreadPool
    {
    public:
        explicit ThreadPool(size_t numThreads = std::thread::hardware_concurrency());
        ~ThreadPool();

        // Non-copyable
        ThreadPool(const ThreadPool &) = delete;
        ThreadPool &operator=(const ThreadPool &) = delete;

        /// Submit a task. Returns a future.
        template <typename F, typename... Args>
        auto submit(F &&f, Args &&...args) -> std::future<std::invoke_result_t<F, Args...>>;

        /// Get number of worker threads.
        [[nodiscard]] size_t size() const { return workers_.size(); }

        /// Get number of pending tasks.
        [[nodiscard]] size_t pendingTasks() const;

        /// Stop all threads (called by destructor).
        void shutdown();

    private:
        void workerLoop();

        std::vector<std::thread> workers_;
        std::queue<std::function<void()>> tasks_;
        mutable std::mutex mutex_;
        std::condition_variable cv_;
        std::atomic<bool> stop_{false};
    };

    // Template implementation (must be in header)
    template <typename F, typename... Args>
    auto ThreadPool::submit(F &&f, Args &&...args) -> std::future<std::invoke_result_t<F, Args...>>
    {
        using ReturnType = std::invoke_result_t<F, Args...>;
        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...));
        auto future = task->get_future();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stop_)
            {
                throw std::runtime_error("ThreadPool: cannot submit after shutdown");
            }
            tasks_.emplace([task]()
                           { (*task)(); });
        }
        cv_.notify_one();
        return future;
    }

} // namespace samvad

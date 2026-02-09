// ============================================================================
// SAMVAD — UIMessageQueue.cpp
// Thread-safe message passing between processing threads and UI
// ============================================================================
#include "samvad/core/UIMessageQueue.h"

namespace samvad
{

    UIMessageQueue::UIMessageQueue(size_t maxSize)
        : maxSize_(maxSize)
    {
    }

    bool UIMessageQueue::push(UIMessage message)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (queue_.size() >= maxSize_)
            {
                dropped_++;
                return false;
            }
            queue_.push(std::move(message));
        }
        cv_.notify_one();
        return true;
    }

    std::optional<UIMessage> UIMessageQueue::tryPop()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty())
            return std::nullopt;

        auto msg = std::move(queue_.front());
        queue_.pop();
        return msg;
    }

    std::optional<UIMessage> UIMessageQueue::popWait(std::chrono::milliseconds timeout)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!cv_.wait_for(lock, timeout, [this]
                          { return !queue_.empty(); }))
        {
            return std::nullopt; // Timeout
        }

        auto msg = std::move(queue_.front());
        queue_.pop();
        return msg;
    }

    std::vector<UIMessage> UIMessageQueue::drainAll()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<UIMessage> messages;
        messages.reserve(queue_.size());
        while (!queue_.empty())
        {
            messages.push_back(std::move(queue_.front()));
            queue_.pop();
        }
        return messages;
    }

    std::vector<UIMessage> UIMessageQueue::drain(size_t maxCount)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<UIMessage> messages;
        size_t count = std::min(maxCount, queue_.size());
        messages.reserve(count);
        for (size_t i = 0; i < count; ++i)
        {
            messages.push_back(std::move(queue_.front()));
            queue_.pop();
        }
        return messages;
    }

    size_t UIMessageQueue::size() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    bool UIMessageQueue::empty() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    void UIMessageQueue::clear()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::queue<UIMessage> empty;
        std::swap(queue_, empty);
    }

    uint64_t UIMessageQueue::droppedCount() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return dropped_;
    }

} // namespace samvad

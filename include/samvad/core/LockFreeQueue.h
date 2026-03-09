// ============================================================================
// SAMVAD — Lock-Free Queue (SPSC)
// Single-Producer Single-Consumer queue for real-time audio thread safety
// ============================================================================
#pragma once

#include <atomic>
#include <array>
#include <optional>
#include <cstddef>

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
#endif

namespace samvad
{

    /// Lock-free SPSC (Single-Producer, Single-Consumer) ring buffer.
    /// Safe for one writer thread and one reader thread with no locks.
    /// Capacity MUST be a power of 2.
    template <typename T, size_t Capacity>
    class LockFreeQueue
    {
        static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of 2");
        static_assert(Capacity > 0, "Capacity must be > 0");

    public:
        LockFreeQueue() = default;

        // Non-copyable, non-movable
        LockFreeQueue(const LockFreeQueue &) = delete;
        LockFreeQueue &operator=(const LockFreeQueue &) = delete;

        /// Try to push an item. Returns false if queue is full.
        /// Only call from the PRODUCER thread.
        bool tryPush(const T &item)
        {
            const size_t currentWrite = writePos_.load(std::memory_order_relaxed);
            const size_t nextWrite = (currentWrite + 1) & mask_;
            if (nextWrite == readPos_.load(std::memory_order_acquire))
            {
                return false; // Queue full
            }
            buffer_[currentWrite] = item;
            writePos_.store(nextWrite, std::memory_order_release);
            return true;
        }

        /// Try to push an item (move semantics). Returns false if queue is full.
        bool tryPush(T &&item)
        {
            const size_t currentWrite = writePos_.load(std::memory_order_relaxed);
            const size_t nextWrite = (currentWrite + 1) & mask_;
            if (nextWrite == readPos_.load(std::memory_order_acquire))
            {
                return false;
            }
            buffer_[currentWrite] = std::move(item);
            writePos_.store(nextWrite, std::memory_order_release);
            return true;
        }

        /// Try to pop an item. Returns std::nullopt if queue is empty.
        /// Only call from the CONSUMER thread.
        std::optional<T> tryPop()
        {
            const size_t currentRead = readPos_.load(std::memory_order_relaxed);
            if (currentRead == writePos_.load(std::memory_order_acquire))
            {
                return std::nullopt; // Queue empty
            }
            T item = std::move(buffer_[currentRead]);
            readPos_.store((currentRead + 1) & mask_, std::memory_order_release);
            return item;
        }

        /// Check if the queue is empty.
        [[nodiscard]] bool empty() const
        {
            return readPos_.load(std::memory_order_acquire) ==
                   writePos_.load(std::memory_order_acquire);
        }

        /// Approximate size (may be slightly inaccurate in concurrent context).
        [[nodiscard]] size_t sizeApprox() const
        {
            const size_t w = writePos_.load(std::memory_order_acquire);
            const size_t r = readPos_.load(std::memory_order_acquire);
            return (w - r) & mask_;
        }

        /// Maximum capacity.
        [[nodiscard]] constexpr size_t capacity() const { return Capacity - 1; }

        /// Reset the queue (NOT thread-safe — call only when both threads are stopped).
        void reset()
        {
            readPos_.store(0, std::memory_order_relaxed);
            writePos_.store(0, std::memory_order_relaxed);
        }

    private:
        static constexpr size_t mask_ = Capacity - 1;
        std::array<T, Capacity> buffer_{};
        alignas(64) std::atomic<size_t> readPos_{0};  // Cache-line aligned
        alignas(64) std::atomic<size_t> writePos_{0}; // Cache-line aligned
    };

} // namespace samvad

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

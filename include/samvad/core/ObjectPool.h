// ============================================================================
// SAMVAD — Object Pool
// Pre-allocated pool to avoid runtime allocation (real-time safe)
// ============================================================================
#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <mutex>
#include <cassert>

namespace samvad
{

    /// Fixed-size object pool for real-time-safe object reuse.
    /// Pre-allocates objects at construction; acquire/release are O(1).
    template <typename T>
    class ObjectPool
    {
    public:
        explicit ObjectPool(size_t poolSize)
        {
            pool_.reserve(poolSize);
            available_.reserve(poolSize);
            for (size_t i = 0; i < poolSize; ++i)
            {
                pool_.push_back(std::make_unique<T>());
                available_.push_back(pool_.back().get());
            }
        }

        // Non-copyable
        ObjectPool(const ObjectPool &) = delete;
        ObjectPool &operator=(const ObjectPool &) = delete;

        /// Acquire an object from the pool. Returns nullptr if pool is exhausted.
        /// Thread-safe.
        T *acquire()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (available_.empty())
            {
                return nullptr;
            }
            T *obj = available_.back();
            available_.pop_back();
            return obj;
        }

        /// Release an object back to the pool.
        /// Thread-safe.
        void release(T *obj)
        {
            if (obj == nullptr)
                return;
            std::lock_guard<std::mutex> lock(mutex_);
            available_.push_back(obj);
        }

        /// Number of currently available objects.
        [[nodiscard]] size_t availableCount() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return available_.size();
        }

        /// Total pool capacity.
        [[nodiscard]] size_t totalCapacity() const
        {
            return pool_.size();
        }

        /// RAII wrapper for automatic release.
        class ScopedObject
        {
        public:
            ScopedObject(ObjectPool &pool, T *obj) : pool_(pool), obj_(obj) {}
            ~ScopedObject() { pool_.release(obj_); }
            ScopedObject(const ScopedObject &) = delete;
            ScopedObject &operator=(const ScopedObject &) = delete;
            ScopedObject(ScopedObject &&other) noexcept : pool_(other.pool_), obj_(other.obj_)
            {
                other.obj_ = nullptr;
            }
            T *get() { return obj_; }
            T *operator->() { return obj_; }
            T &operator*() { return *obj_; }
            explicit operator bool() const { return obj_ != nullptr; }

        private:
            ObjectPool &pool_;
            T *obj_;
        };

        /// Acquire with RAII — automatically released when ScopedObject goes out of scope.
        ScopedObject acquireScoped()
        {
            return ScopedObject(*this, acquire());
        }

    private:
        std::vector<std::unique_ptr<T>> pool_;
        std::vector<T *> available_;
        mutable std::mutex mutex_;
    };

} // namespace samvad

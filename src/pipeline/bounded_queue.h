#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

namespace vcf::pipeline {

// Thread-safe bounded queue with backpressure.
// Producers block when full, consumers block when empty.
// close() signals no more items will be pushed.
template <typename T>
class BoundedQueue {
public:
    explicit BoundedQueue(size_t max_size)
        : max_size_(max_size), closed_(false) {}

    // Push an item. Blocks if queue is full.
    // Returns false if queue was closed before push.
    bool push(T item) {
        std::unique_lock lock(mutex_);
        not_full_.wait(lock, [this] {
            return queue_.size() < max_size_ || closed_;
        });

        if (closed_) return false;

        queue_.push(std::move(item));
        not_empty_.notify_one();
        return true;
    }

    // Pop an item. Blocks if queue is empty.
    // Returns nullopt if queue is closed and empty.
    std::optional<T> pop() {
        std::unique_lock lock(mutex_);
        not_empty_.wait(lock, [this] {
            return !queue_.empty() || closed_;
        });

        if (queue_.empty()) return std::nullopt;

        T item = std::move(queue_.front());
        queue_.pop();
        not_full_.notify_one();
        return item;
    }

    // Signal that no more items will be pushed.
    // Unblocks all waiting consumers.
    void close() {
        std::unique_lock lock(mutex_);
        closed_ = true;
        not_empty_.notify_all();
        not_full_.notify_all();
    }

    bool is_closed() const {
        std::unique_lock lock(mutex_);
        return closed_;
    }

    size_t size() const {
        std::unique_lock lock(mutex_);
        return queue_.size();
    }

private:
    mutable std::mutex      mutex_;
    std::condition_variable not_full_;
    std::condition_variable not_empty_;
    std::queue<T>           queue_;
    size_t                  max_size_;
    bool                    closed_;
};

}  // namespace vcf::pipeline
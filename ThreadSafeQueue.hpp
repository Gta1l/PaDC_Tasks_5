#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>
#include <atomic>


template <typename T>
class ThreadSafeQueue {
public:
    explicit ThreadSafeQueue(std::size_t max_size = 4096)
        : max_size_(max_size) {}


    bool try_push(T item) {
        std::unique_lock lock(mutex_);
        if (queue_.size() >= max_size_) return false;
        queue_.push(std::move(item));
        cv_not_empty_.notify_one();
        return true;
    }

    void push(T item) {
        std::unique_lock lock(mutex_);
        cv_not_full_.wait(lock, [this] {
            return queue_.size() < max_size_ || done_;
        });
        if (done_) return;
        queue_.push(std::move(item));
        cv_not_empty_.notify_one();
    }


    std::optional<T> pop() {
        std::unique_lock lock(mutex_);
        cv_not_empty_.wait(lock, [this] {
            return !queue_.empty() || done_;
        });
        if (queue_.empty()) return std::nullopt;
        T item = std::move(queue_.front());
        queue_.pop();
        cv_not_full_.notify_one();
        return item;
    }


    void shutdown() {
        {
            std::lock_guard lock(mutex_);
            done_ = true;
        }
        cv_not_empty_.notify_all();
        cv_not_full_.notify_all();
    }

    bool is_done()  const noexcept { return done_; }
    bool empty() {
        std::lock_guard lock(mutex_);
        return queue_.empty();
    }
    std::size_t size() {
        std::lock_guard lock(mutex_);
        return queue_.size();
    }

private:
    std::queue<T>           queue_;
    mutable std::mutex      mutex_;
    std::condition_variable cv_not_empty_;
    std::condition_variable cv_not_full_;
    std::size_t             max_size_;
    std::atomic<bool>       done_{false};
};

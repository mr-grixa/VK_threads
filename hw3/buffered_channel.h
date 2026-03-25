#pragma once

#include <optional>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <stdexcept>

template <class T>
class BufferedChannel {
    std::queue<T> buffer_;
    std::mutex mutex_;
    std::condition_variable cv_not_full_;
    std::condition_variable cv_not_empty_;
    bool closed_ = false;
    size_t capacity_;
public:
    explicit BufferedChannel(int size){
        capacity_ = size; 
    }

    void Send(const T& value) {
        std::unique_lock lock(mutex_);
        cv_not_full_.wait(lock, [&]{
            return buffer_.size() < capacity_ || closed_;
        });
        if (closed_) throw std::runtime_error("channel is closed");
        buffer_.push(value);
        cv_not_empty_.notify_one();
    }

    std::optional<T> Recv() {
        std::unique_lock lock(mutex_);
        cv_not_empty_.wait(lock, [&]{
            return !buffer_.empty() || closed_;
        });
        if (buffer_.empty()) return std::nullopt;
        T value = std::move(buffer_.front());
        buffer_.pop();
        cv_not_full_.notify_one();
        return value;
    }

    void Close() {
        std::unique_lock lock(mutex_);
        closed_ = true;
        cv_not_full_.notify_all();
        cv_not_empty_.notify_all();
    }
};
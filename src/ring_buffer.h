#pragma once
#include <atomic>
#include <vector>
#include <cassert>

// Lock-Free Single-Producer/Single-Consumer (SPSC) Ring Buffer
// Uses std::atomic to safely coordinate indices without mutexes.
template <typename T, size_t Size>
class RingBuffer {
public:
    RingBuffer() : head_(0), tail_(0) {}

    // Producer calls this
    bool push(const T& item) {
        size_t current_head = head_.load(std::memory_order_relaxed);
        size_t next_head = (current_head + 1) % Size;

        // Check if full (next_head hits tail)
        if (next_head == tail_.load(std::memory_order_acquire)) {
            return false; // Buffer Full
        }

        buffer_[current_head] = item;
        head_.store(next_head, std::memory_order_release);
        return true;
    }

    // Consumer calls this
    bool pop(T& item) {
        size_t current_tail = tail_.load(std::memory_order_relaxed);

        // Check if empty
        if (current_tail == head_.load(std::memory_order_acquire)) {
            return false; // Buffer Empty
        }

        item = buffer_[current_tail];
        tail_.store((current_tail + 1) % Size, std::memory_order_release);
        return true;
    }

    // For monitoring (approximate size)
    size_t size() const {
        size_t h = head_.load(std::memory_order_relaxed);
        size_t t = tail_.load(std::memory_order_relaxed);
        if (h >= t) return h - t;
        return Size - (t - h);
    }

private:
    T buffer_[Size];
    std::atomic<size_t> head_;
    std::atomic<size_t> tail_;
};
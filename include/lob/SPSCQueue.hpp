#pragma once
#include <atomic>
#include <array>
#include <cassert>
#include <cstddef>
#include <type_traits>

namespace lob {

// T must be trivially copyable (we copy Order by value)
template<typename T, size_t Capacity>
requires (Capacity >= 2)
class SPSCQueue {
    static_assert(std::is_trivially_copyable_v<T>, "SPSCQueue requires trivially copyable T");
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be power of two");

public:
    SPSCQueue() noexcept : head_(0), tail_(0) {}

    // push returns false if full
    bool push(const T& item) noexcept {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t next = (tail + 1) & mask();
        if (next == head_.load(std::memory_order_acquire)) {
            return false; // full
        }
        buffer_[tail] = item;
        tail_.store(next, std::memory_order_release);
        return true;
    }

    // pop returns false if empty
    bool pop(T &out) noexcept {
        const size_t head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire)) {
            return false; // empty
        }
        out = buffer_[head];
        head_.store((head + 1) & mask(), std::memory_order_release);
        return true;
    }

    bool empty() const noexcept {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }

private:
    static constexpr size_t mask() noexcept { return Capacity - 1; }

    alignas(64) std::atomic<size_t> head_;
    alignas(64) std::atomic<size_t> tail_;
    // buffer lives after the atomics to reduce false sharing
    std::array<T, Capacity> buffer_;
};

} // namespace lob
/*
Why this design? 
SPSC relaxed ordering is the fastest for single-producer single-consumer flow (Gateway -> Matching Engine). It uses value copying of Order (cheap because Order is small and trivially copyable), so no heap allocation in push/pop.*/
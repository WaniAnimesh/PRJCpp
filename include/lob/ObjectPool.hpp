//This pool exposes acquire() / release() and is implemented as a lock-free freelist over an array of nodes. The hot path (matching) should not allocate — allocation is done by the gateway which also uses this pool (but you can avoid allocations entirely by sending Order by value through the SPSC queue). Pool is available for object lifecycle management in the gateway or admin interfaces.
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <new>
#include <cassert>

namespace lob {

template<typename T, size_t Capacity>
class ObjectPool {
    static_assert(Capacity > 0, "Capacity must be > 0");
public:
    ObjectPool() noexcept {
        for (size_t i = 0; i < Capacity; ++i) {
            nodes_[i].next.store(static_cast<int>(i + 1), std::memory_order_relaxed);
        }
        nodes_[Capacity - 1].next.store(-1, std::memory_order_relaxed);
        free_head_.store(0, std::memory_order_relaxed);
    }

    // Acquire an object (return pointer or nullptr if exhausted)
    T* acquire() noexcept {
        int head = free_head_.load(std::memory_order_acquire);
        while (head != -1) {
            int next = nodes_[head].next.load(std::memory_order_relaxed);
            if (free_head_.compare_exchange_weak(head, next, std::memory_order_acq_rel)) {
                // placement-new construct in place
                T* ptr = reinterpret_cast<T*>(&nodes_[head].storage);
                new (ptr) T();
                return ptr;
            }
        }
        return nullptr; // exhausted
    }

    // Release (call destructor and push back into freelist)
    void release(T* tptr) noexcept {
        if (!tptr) return;
        // compute index
        auto base = reinterpret_cast<uint8_t*>(&nodes_[0].storage);
        auto ptr  = reinterpret_cast<uint8_t*>(tptr);
        size_t idx = (ptr - base) / sizeof(nodes_[0].storage);
        // destructor
        tptr->~T();

        int old_head = free_head_.load(std::memory_order_acquire);
        while (true) {
            nodes_[idx].next.store(old_head, std::memory_order_relaxed);
            if (free_head_.compare_exchange_weak(old_head, static_cast<int>(idx), std::memory_order_acq_rel)) {
                return;
            }
        }
    }

private:
    struct Node {
        alignas(64) std::atomic<int> next;
        // storage for T, don't construct yet
        alignas(alignof(T)) unsigned char storage[sizeof(T)];
    };
    alignas(64) std::array<Node, Capacity> nodes_;
    alignas(64) std::atomic<int> free_head_;
};

} // namespace lob

/*Notes:
acquire()/release() are lock-free.

The gateway may call acquire() while producing orders; matching engine reads Order objects by value from the SPSC queue and does not call heap allocs.

If you prefer simpler memory management, swap in a std::pmr::monotonic_buffer_resource pre-allocated buffer for warmup workloads; the above pool is explicit and demonstrates low-level competency.
*/
#pragma once

#include <atomic>

namespace ttas {
inline std::atomic<bool> busy{false};

inline void lock() {
    while (busy.exchange(true, std::memory_order_acquire)) {
        // failed to lock, wait for unlock
        while (busy.load(std::memory_order_relaxed)) {
            // still locked, keep watching...
        }
        // unlocked, retry lock
    }

}

inline void unlock() {
    busy.store(false, std::memory_order_release);
}
}  // namespace ttas

namespace ticket {
inline std::atomic<unsigned> next_ticket{0};
inline std::atomic<unsigned> now_serving{0};

inline unsigned lock() {
    auto ticket_id = next_ticket.fetch_add(1, std::memory_order_relaxed);
    while (now_serving.load(std::memory_order_relaxed) != ticket_id) {
        // wait in queue
    }
    return now_serving.load(std::memory_order_acquire);
}

inline void unlock(unsigned ticket) {
    now_serving.store(ticket + 1, std::memory_order_release);
}
}  // namespace ticket

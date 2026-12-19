#pragma once

#include <atomic>

#ifndef MCS_LAYOUT
#define MCS_LAYOUT 0
#endif

// A: compact, B: one 64-byte line per node, C: one line per field.
constexpr auto node_alignment = MCS_LAYOUT == 0 ? alignof(std::atomic<void*>) : 64;
constexpr auto flag_alignment = MCS_LAYOUT == 2 ? 64 : alignof(std::atomic<bool>);

struct alignas(node_alignment) Node {
    std::atomic<Node*> next{nullptr};
    alignas(flag_alignment) std::atomic<bool> waiting{false};
};

inline std::atomic<Node*> tail{nullptr};

using std::memory_order;

inline void lock(Node* me) {
    // 0. clean up to initial state
    me->waiting.store(false, memory_order::relaxed);
    me->next.store(nullptr, memory_order::relaxed);
    // 1. add me into the sequence
    auto prev = tail.exchange(me, memory_order::acq_rel);
    // 1.1 now tail is me, check if a prev exists
    if (prev) {
        // prev exists: wait for prev

        // indicate that I'm waiting
        me->waiting.store(true, memory_order::relaxed);
        // publish to prev
        prev->next.store(me, memory_order::release);
        while (me->waiting.load(memory_order::acquire)) {}
        // got woken up by prev, lock acquired
        return;
    } else {
        // no prev at all, lock acquired
        return;
    }
}

inline void unlock(Node* me) {
    auto expected_tail = me;
    while (!tail.compare_exchange_weak(expected_tail, nullptr, memory_order::release)) {
        // failed! check if spurious
        if (expected_tail == me) {
            // spurious, try again
        } else {
            // tail is not me, There should be a successor to wake up
            // wait for successor to publish itself...
            Node* succ = nullptr;
            while ((succ = me->next.load(memory_order::acquire)) == nullptr) {}
            // got my successor, wake it up
            succ->waiting.store(false, memory_order::release);
            return;
        }
    }
    // CAS successful, tail is clear
    return;
}

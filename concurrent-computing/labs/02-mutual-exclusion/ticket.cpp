// Lab 02: Check FIFO admission for a learner-written ticket lock.
// Use relaxed ticket allocation and acquire/release handoff, with no RMW on unlock.
// Expect 8 workers x 1000 entries to record tickets 0 through 7999 in order.

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

#include "spinlocks.hpp"

using ticket::lock;
using ticket::unlock;

int main() {
    constexpr unsigned workers = 8;
    constexpr unsigned iterations = 1000;
    constexpr unsigned total = workers * iterations;
    std::vector<unsigned> history(total);
    std::atomic<unsigned> entry_index{0};

    auto worker = [&] {
        for (unsigned i = 0; i < iterations; ++i) {
            const auto ticket = lock();
            const auto slot = entry_index.fetch_add(1, std::memory_order_relaxed);
            history[slot] = ticket;
            unlock(ticket);
        }
    };

    std::vector<std::jthread> threads;
    for (unsigned i = 0; i < workers; ++i) {
        threads.emplace_back(worker);
    }
    for (auto& thread : threads) {
        thread.join();
    }

    for (unsigned i = 0; i < total; ++i) {
        if (history[i] != i) {
            std::cerr << "FIFO mismatch at entry " << i
                      << ": observed ticket " << history[i] << '\n';
            return EXIT_FAILURE;
        }
    }
    std::cout << "PASS: " << total << " tickets observed in FIFO order\n";
}

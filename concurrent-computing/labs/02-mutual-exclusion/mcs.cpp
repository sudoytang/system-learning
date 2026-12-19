// Lab 02: Implement an MCS lock with one reusable node per worker.
// Use explicit memory orders, no mutex and no allocation in the lock.
// Expect exclusive entry, all iterations completed and an empty queue at rest.

#include <atomic>
#include <barrier>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

#include "mcs_lock.hpp"

bool run_case(int workers, int iterations) {
    std::cout << "Workers: " << workers << ", iterations: " << iterations << std::endl;
    std::vector<Node> nodes(workers);
    std::barrier start(workers);
    std::atomic<int> inside{0};
    std::atomic<int> count{0};

    auto worker = [&](int id) {
        Node* me = &nodes[id];
        start.arrive_and_wait();
        for (int i = 0; i < iterations; ++i) {
            lock(me);
            if (inside.fetch_add(1, std::memory_order_relaxed) != 0) {
                std::cerr << "FAIL: overlapping critical sections\n";
                std::exit(EXIT_FAILURE);
            }
            // Keep the probe race-free even if the lock admits two workers.
            int value = count.load(std::memory_order_relaxed);
            count.store(value + 1, std::memory_order_relaxed);
            inside.fetch_sub(1, std::memory_order_relaxed);
            unlock(me);
        }
    };

    std::vector<std::jthread> threads;
    for (int id = 0; id < workers; ++id) {
        threads.emplace_back(worker, id);
    }
    for (auto& thread : threads) {
        thread.join();
    }

    if (tail.load() != nullptr) {
        std::cerr << "FAIL: queue not empty after all workers joined\n";
        return false;
    }
    if (count.load() != workers * iterations) {
        std::cerr << "FAIL: unexpected count " << count.load() << '\n';
        return false;
    }
    std::cout << "PASS: " << count.load() << " entries\n";
    return true;
}

int main() {
    return run_case(1, 1000) && run_case(2, 5000) && run_case(8, 1000)
               ? EXIT_SUCCESS : EXIT_FAILURE;
}

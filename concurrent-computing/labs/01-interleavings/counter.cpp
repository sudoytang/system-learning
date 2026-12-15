// Lab 01: Reproduce lost updates deterministically without a C++ data race.
// Use separate relaxed atomic loads and stores with a local increment.
// Coordinate workers with std::barrier so all local increments finish before
// any store and all stores finish before the next round's first load.
// For T workers and N rounds, expect a final count of N and (T - 1) * N lost updates.

#include <atomic>
#include <barrier>
#include <charconv>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>
#include <thread>
#include <vector>

bool parse_int(std::string_view text, int& value) {
    const auto end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);
    return error == std::errc{} && ptr == end;
}

int main(int argc, char* argv[]) {
    int thread_count, iterations;
    if (argc != 3 || !parse_int(argv[1], thread_count) || thread_count < 2 ||
        thread_count > std::barrier<>::max() ||
        !parse_int(argv[2], iterations) || iterations < 1) {
        std::cerr << "Usage: ./counter <thread_count >= 2> <iterations >= 1>\n";
        return EXIT_FAILURE;
    }

    std::atomic<int> counter{0};
    // DONE: Set up synchronization with std::barrier.
    std::barrier sync_point{thread_count};
    auto worker = [&] {
        for (int i = 0; i < iterations; ++i) {
            auto tmp = counter.load(std::memory_order_relaxed);
            tmp++;
            sync_point.arrive_and_wait();
            counter.store(tmp, std::memory_order_relaxed);
            // DONE: Implement load, local increment, and store.
            // DONE: Coordinate workers to force the intended interleaving.
            sync_point.arrive_and_wait();
        }
    };

    std::vector<std::thread> workers;
    try {
        workers.reserve(thread_count);
        for (int i = 0; i < thread_count; ++i) {
            workers.emplace_back(worker);
        }
    } catch (const std::exception& error) {
        // A partial group cannot finish the barrier, so joining would hang.
        std::cerr << "Cannot start workers: " << error.what() << '\n';
        std::exit(EXIT_FAILURE);
    }
    for (auto& thread : workers) {
        thread.join();
    }

    const long long expected = 1LL * thread_count * iterations;
    const int actual = counter.load(std::memory_order_relaxed);
    std::cout << "Threads: " << thread_count << '\n'
              << "Iterations: " << iterations << '\n'
              << "Expected without lost updates: " << expected << '\n'
              << "Actual counter: " << actual << '\n'
              << "Lost updates: " << expected - actual << '\n';
}

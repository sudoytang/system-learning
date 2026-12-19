// Lab 02: Protect a plain int with a spinlock.
// Use a shared atomic Boolean with acquire on lock and release on unlock.
// No mutex or atomic counter. Expect T * N increments after all workers join.
// Challenge 2.9: Reduce repeated RMW attempts under contention using TTAS.

#include <atomic>
#include <limits>
#include <charconv>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>
#include <thread>
#include <vector>

#include "spinlocks.hpp"

using ttas::lock;
using ttas::unlock;

bool parse_int(std::string_view text, int& value) {
    const auto end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);
    return error == std::errc{} && ptr == end;
}

int main(int argc, char* argv[]) {
    int thread_count, iterations;
    if (argc != 3 || !parse_int(argv[1], thread_count) || thread_count < 2 ||
        !parse_int(argv[2], iterations) || iterations < 1) {
        std::cerr << "Usage: ./counter <thread_count >= 2> <iterations >= 1>\n";
        return EXIT_FAILURE;
    }

    if (iterations > std::numeric_limits<int>::max() / thread_count) {
        std::cerr << "Counter would overflow\n";
        return EXIT_FAILURE;
    }

    int counter = 0;
    auto worker = [&] {
        for (int i = 0; i < iterations; ++i) {
            lock();
            ++counter;
            unlock();
        }
    };

    std::vector<std::jthread> workers;
    try {
        workers.reserve(thread_count);
        for (int i = 0; i < thread_count; ++i) {
            workers.emplace_back(worker);
        }
    } catch (const std::exception& error) {
        std::cerr << "Cannot start workers: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    for (auto& thread : workers) {
        thread.join();
    }

    const int expected = thread_count * iterations;
    std::cout << "Expected: " << expected << ", actual: " << counter << '\n';
    return counter == expected ? EXIT_SUCCESS : EXIT_FAILURE;
}

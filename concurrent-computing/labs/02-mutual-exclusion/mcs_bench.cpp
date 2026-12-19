// Compare MCS layouts on Linux with 64-byte lines and pinned workers.
// Check one counter increment per acquisition and an empty queue after drain.
#include "mcs_lock.hpp"
#include <barrier>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <sched.h>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    const int n = std::atoi(argv[1]);
    if (n < 1 || n > 12) return 1;
    cpu_set_t allowed;
    if (sched_getaffinity(0, sizeof(allowed), &allowed)) return 1;
    std::vector<int> cpus;
    for (int i = 0; i < CPU_SETSIZE; ++i)
        if (CPU_ISSET(i, &allowed)) cpus.push_back(i);

    alignas(64) Node nodes[12];
    alignas(64) unsigned long counter = 0;
    struct alignas(64) Stats {
        unsigned long entries = 0;
        unsigned long completed = 0;
        unsigned long samples = 0;
        Clock::duration wait{};
    };
    Stats stats[12];
    Clock::time_point end;
    int phase = 0;
    std::barrier start(n, [&]() noexcept {
        end = Clock::now() + (phase++ ? 200ms : 50ms);
    });

    auto worker = [&](int i) {
        cpu_set_t mask;
        CPU_ZERO(&mask);
        CPU_SET(cpus[i % cpus.size()], &mask);
        if (sched_setaffinity(0, sizeof(mask), &mask)) std::abort();
        auto& s = stats[i];
        for (int pass = 0; pass < 3; ++pass) {
            start.arrive_and_wait();
            auto before = Clock::now();
            while (before < end) {
                lock(&nodes[i]);
                auto acquired = pass == 2 ? Clock::now() : before;
                ++counter;
                unlock(&nodes[i]);
                auto after = Clock::now();
                ++s.entries;
                if (pass == 1 && after < end) ++s.completed;
                if (pass == 2) {
                    s.wait += acquired - before;
                    ++s.samples;
                }
                before = Clock::now();
            }
        }
    };
    std::vector<std::jthread> threads;
    for (int i = 0; i < n; ++i) threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
    unsigned long entries = 0, completed = 0, samples = 0;
    Clock::duration wait{};
    for (const auto& s : stats) {
        entries += s.entries;
        completed += s.completed;
        samples += s.samples;
        wait += s.wait;
    }
    if (counter != entries || tail.load() || !samples) return 1;
    std::printf("%zu,%lu,%.1f,%lu\n", sizeof(Node), completed * 5,
                std::chrono::duration<double, std::nano>(wait).count() / samples, samples);
}

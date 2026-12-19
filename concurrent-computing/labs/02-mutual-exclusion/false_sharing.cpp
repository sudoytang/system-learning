// Compare compact and padded counters with exactly one writer per counter.
// Pin workers on Linux, preserve every update and verify final counts.
// Expect padding to reduce contention. Measure the penalty for each operation.
#include <atomic>
#include <barrier>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <sched.h>
#include <thread>
#include <vector>

using Word = unsigned long;
using Clock = std::chrono::steady_clock;
constexpr int iterations = 5'000'000;
constexpr int max_workers = 6;

template<class T, int alignment>
struct alignas(alignment) Slot {
    T value{};
};

[[gnu::noinline]] void increment(volatile Word& v, int n) {
    for (int i = 0; i < n; ++i) v = v + 1;
}

[[gnu::noinline]] void increment(std::atomic<Word>& v, int n) {
    for (int i = 0; i < n; ++i) v.fetch_add(1, std::memory_order_relaxed);
}

template<class T, int stride>
void run(int workers, int trial, char variant) {
    static_assert(sizeof(Slot<T, stride>) == stride);
    alignas(64) Slot<T, stride> counters[max_workers];
    Clock::time_point start, finish;
    std::barrier ready(workers, [&]() noexcept { start = Clock::now(); });
    std::barrier done(workers, [&]() noexcept { finish = Clock::now(); });
    auto worker = [&](int id) {
        cpu_set_t cpus;
        CPU_ZERO(&cpus);
        CPU_SET(id, &cpus);
        if (sched_setaffinity(0, sizeof(cpus), &cpus)) {
            std::perror("sched_setaffinity");
            std::abort();
        }
        auto& value = counters[id].value;
        increment(value, 50000);
        value = 0;
        ready.arrive_and_wait();
        increment(value, iterations);
        done.arrive_and_wait();
    };
    std::vector<std::jthread> threads;
    for (int i = 0; i < workers; ++i) threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
    for (int i = 0; i < workers; ++i) {
        if (counters[i].value != iterations) std::abort();
    }
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(finish-start).count();
    std::printf("%d,%d,%c,%d,%lld\n", workers, trial, variant, iterations,
                static_cast<long long>(ns));
}

int main() {
    using Atomic = std::atomic<Word>;
    static_assert(Atomic::is_always_lock_free && sizeof(Word) == 8);
    using Case = void (*)(int, int, char);
    Case cases[] = {run<volatile Word, 8>, run<volatile Word, 64>,
                    run<Atomic, 8>, run<Atomic, 64>};
    std::puts("workers,trial,variant,iterations_per_worker,elapsed_ns");
    for (int workers = 1; workers <= max_workers; ++workers) {
        for (int trial = 0; trial < 8; ++trial) {
            for (int i = 0; i < 4; ++i) {
                int index = (trial + (trial < 4 ? i : 4 - i)) % 4;
                cases[index](workers, trial + 1, 'A' + index);
            }
        }
        std::fflush(stdout);
    }
}

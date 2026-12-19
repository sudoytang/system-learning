// Compare five locks on six Linux CPUs. Keep the payload identical across locks.
// Verify all acquisitions after draining. Measure latency separately from throughput.
#include "mcs_lock.hpp"
#include "spinlocks.hpp"
#include <algorithm>
#include <barrier>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <mutex>
#include <sched.h>
#include <string_view>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr auto window = 5s;
using Word = unsigned long long;

struct TAS {
    void enter() { while (ttas::busy.exchange(true, std::memory_order_acquire)) {} }
    void leave() { ttas::unlock(); }
};
struct TTAS {
    void enter() { ttas::lock(); }
    void leave() { ttas::unlock(); }
};
struct Ticket {
    unsigned id;
    void enter() { id = ticket::lock(); }
    void leave() { ticket::unlock(id); }
};
struct MCS {
    Node node;
    void enter() { lock(&node); }
    void leave() { unlock(&node); }
};
struct Mutex {
    inline static std::mutex shared;
    void enter() { shared.lock(); }
    void leave() { shared.unlock(); }
};

[[gnu::noinline]] Word compute(Word x) {
    for (int i = 0; i < 8192; ++i) x = (x ^ (x >> 27)) * 0x2545f4914f6cdd1dULL;
    return x;
}

struct alignas(64) Stats {
    Word entries = 0, completed = 0, checksum = 0;
    std::vector<unsigned long> waits;
};

template<class Lock>
void run(std::string_view mode) {
    const int n = mode == "over" ? 12 : 6;
    const bool outside = mode == "low", inside = mode == "long";
    alignas(64) Word counter = 0;
    alignas(64) Word payload = 1;
    Stats stats[12];
    Clock::time_point deadline, begin;
    std::clock_t cpu_start;
    double cpu_ms = 0, wall_ms = 0;
    int phase = 0;
    std::barrier start(n, [&]() noexcept {
        cpu_start = std::clock();
        begin = Clock::now();
        deadline = begin + (phase == 0 ? 50ms : window);
    });
    std::barrier end(n, [&]() noexcept {
        if (phase == 1) {
            wall_ms = std::chrono::duration<double, std::milli>(Clock::now()-begin).count();
            cpu_ms = 1000.0 * (std::clock()-cpu_start) / CLOCKS_PER_SEC;
        }
        ++phase;
    });
    auto worker = [&](int id) {
        cpu_set_t mask;
        CPU_ZERO(&mask);
        CPU_SET(id % 6, &mask);
        if (sched_setaffinity(0, sizeof(mask), &mask)) {
            std::perror("sched_setaffinity");
            std::abort();
        }
        Lock handle;
        auto& s = stats[id];
        Word local = id + 1;
        for (int pass = 0; pass < 3; ++pass) {
            start.arrive_and_wait();
            while (Clock::now() < deadline) {
                if (outside) local = compute(local);
                auto before = pass == 2 ? Clock::now() : begin;
                handle.enter();
                auto acquired = pass == 2 ? Clock::now() : begin;
                if (inside) payload = compute(payload);
                ++counter;
                handle.leave();
                ++s.entries;
                if (pass == 1 && Clock::now() < deadline) ++s.completed;
                if (pass == 2) s.waits.push_back(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(acquired-before).count());
            }
            end.arrive_and_wait();
        }
        s.checksum = local;
    };
    std::vector<std::jthread> threads;
    for (int i = 0; i < n; ++i) threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();

    Word entries = 0, total = 0, squares = 0, sum = 0;
    std::vector<unsigned long> waits;
    for (auto& s : stats) {
        entries += s.entries;
        total += s.completed;
        squares += s.completed * s.completed;
        payload ^= s.checksum;
        for (auto w : s.waits) sum += w;
        waits.insert(waits.end(), s.waits.begin(), s.waits.end());
    }
    if (entries != counter || waits.empty() || !total || tail.load() ||
        ticket::next_ticket.load() != ticket::now_serving.load() || ttas::busy.load())
        std::abort();
    const auto max_wait = *std::max_element(waits.begin(), waits.end());
    auto p99 = waits.end() - 1 - waits.size()/100;
    std::nth_element(waits.begin(), p99, waits.end());
    std::printf("%d,%.1f,%.3f,%.3f,%.6f,%zu,%.1f,%lu,%lu,%llu", n, total / std::chrono::duration<double>(window).count(),
                cpu_ms, wall_ms, double(total)*total/(n*squares), waits.size(),
                double(sum)/waits.size(), *p99, max_wait, payload);
    for (int i = 0; i < n; ++i) std::printf("%c%llu", i ? ':' : ',', stats[i].completed);
    std::printf(",%lld", static_cast<long long>(window.count() * 1000));
    for (int i = 0; i < n; ++i) {
        auto& w = stats[i].waits;
        std::printf("%c%zu", i ? ':' : ',', w.size());
    }
    for (int i = 0; i < n; ++i) {
        auto& w = stats[i].waits;
        std::printf("%c%lu", i ? ':' : ',', w.empty() ? 0UL : *std::max_element(w.begin(), w.end()));
    }
    std::puts("");
}

int main(int argc, char** argv) {
    if (argc != 3) return 1;
    std::string_view name = argv[1], mode = argv[2];
    if (mode!="high" && mode!="low" && mode!="long" && mode!="over") return 1;
    if (name=="TAS") run<TAS>(mode);
    else if (name=="TTAS") run<TTAS>(mode);
    else if (name=="Ticket") run<Ticket>(mode);
    else if (name=="MCS") run<MCS>(mode);
    else if (name=="mutex") run<Mutex>(mode);
    else return 1;
}

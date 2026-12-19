# Lab 02 — Mutual exclusion

## First question

Two workers share an atomic Boolean named busy, initially false. Assume
sequential consistency. Each worker follows the same protocol.

1. Read busy repeatedly until a read returns false.
2. Store true into busy.
3. Enter the critical section.
4. Leave the critical section and store false into busy.

Can both workers be inside the critical section at once? Give a legal
interleaving or explain why none exists. Include the value each read returns.
Treat the read and store as separate steps. Stop before implementing a lock.

## Challenge 2.3 — Test-and-set spinlock

Run `make test` to check [counter.cpp](counter.cpp), or use
`make run THREADS=4 ITERATIONS=10000` for one case.

On 2026-12-16, the 2 × 1000, 4 × 10000 and 8 × 10000 runs returned
2000, 40000 and 80000 respectively.

Only one exchange can read false between releases. The
unlock store has release semantics. The successful exchange
that reads that store has acquire semantics. This orders ordinary counter
accesses across successive owners. The final read follows all joins.
The lock gives no bound on how long a particular waiter may spin.

## Challenge 2.5 — Lock handoff

All four combinations retain exclusive ownership of the flag. Only acquire
exchange paired with release store orders the ordinary counter accesses
across owners in this exercise. A successful exchange reads the previous
owner's false, completing the synchronization edge.

For isolated lock and unlock functions, GCC 14.2.0 on x86-64 with
`-std=c++20 -O2 -pthread -S -masm=intel` emitted the same instructions
for all four combinations (relaxed or acquire exchange, relaxed or release
store). Acquisition used xchg and release used mov. The original seq_cst
version used xchg for both. This observation does not establish equivalence
under the C++ memory model or predict code after inlining.

## Challenge 2.6 — Acquire and release

The updated lock passed all three cases on 2026-12-16. GCC 14.2 at -O2
emitted a memory xchg for acquisition and a byte mov for unlock on x86-64.
The C++ proof relies on the release/acquire handoff, independently of this
particular instruction selection.

## Challenges 2.8–2.9 — Test-and-test-and-set

The original TAS baseline repeatedly attempted a write while waiting:

```cpp
while (busy.exchange(true, std::memory_order_acquire)) {}
```

Change only lock() to reduce repeated RMW attempts while the lock is held.
Keep the uncontended path to a single exchange. A polling load must never
grant ownership. Keep unlock() and the plain counter unchanged. Run
`make test` for correctness checks. These checks do not measure cache traffic.

TTAS passed all three baseline cases and 32 × 1000 on 2026-12-16.
GCC 14.2 at -O2 emitted xchg for acquisition and movzx for polling.
Multiple waiters can observe the same unlock and retry together.
The tests check the final count, not the number of retries or ownership transfers.

## Challenge 2.13 — TTAS starvation

Consider two workers sharing one CPU and repeatedly requesting the lock.
Preempt T1 while it holds the lock. T2 runs for a full time slice and
only observes a busy lock. Resume T1, let it release and reacquire the
lock, then preempt it again while it holds the lock. Repeat indefinitely.

Both threads run infinitely often and T1 completes infinitely many critical
sections. T2 never acquires the lock. This schedule disproves starvation
freedom even under fair CPU scheduling.

## Challenge 2.16 — Ticket lock FIFO test

Check [ticket.cpp](ticket.cpp) with `make test-ticket`.
The existing `make test` still checks TTAS.

The first operation after lock returns reserves a unique slot in a fixed-size
vector using a relaxed atomic increment. Each worker writes only its own slots.
Joining the workers makes their writes visible to the checker. A pass confirms
the observed order at the reservation points. Overlapping critical sections
could still reserve slots in order, so FIFO observations alone cannot prove
mutual exclusion or correct publication of protected data.

On 2026-12-17 the original test passed with 8000 entries. A temporary
variant synchronized worker starts, checked the final acquire load against
the issued ticket and recorded the issued ticket. All ten runs passed.

## Challenge 2.17 — MCS enqueue race

T1 holds the lock. T2 exchanges the tail and pauses before linking itself
to T1. T3 exchanges the tail and obtains T2 as its predecessor. The tail
now points to T3 while T1 still sees a null next pointer.

T1's strong CAS from its own node to null fails. The observed tail cannot
identify the immediate successor. T1 must keep its node alive until T2
publishes the link and hand off to T2. Returning early can strand T2 and
let it write through a pointer to a node whose lifetime has ended.

## Challenge 2.18 — Weak CAS during unlock

With a sole owner, a spurious failure leaves tail pointing to the owner.
Waiting for a successor at that point can spin forever. A failed weak CAS
that started with expected equal to me reports the value it observed.
Distinguish a matching observation from a mismatch before retrying.

## Challenge 2.19 — CAS retry invariant

Only the owner may remove its own node from the tail. If the first CAS
observes node1 instead of node0, reusing the updated expected value can
clear node1 on the next attempt. T1 loses its handoff and T2 can bypass it.
Retry only after a spurious failure. A mismatch requires waiting for the
successor link and handing off ownership.

## Challenge 2.20 — Lost wakeup

With sequential consistency, linking a node before setting waiting to true
allows the predecessor to hand off by storing false, only for the successor
to overwrite that signal with true. Initialize waiting before publishing the
link. The predecessor can then grant ownership even before polling begins.

## Challenge 2.21 — MCS lock

Review the shared implementation in [mcs_lock.hpp](mcs_lock.hpp) and tests in [mcs.cpp](mcs.cpp). The initial version used default sequential consistency.
Each worker reuses one node across acquisitions. Its address stays valid until
all workers join. Consider both an empty queue and an enqueue interrupted
between updating the tail and linking the successor.

Run `make test-mcs`. The cases use 1 × 1000, 2 × 5000 and 8 × 1000 entries.
The harness checks for observed overlap, lost increments and a nonempty final
queue. The probe uses atomics so concurrent entry alone cannot cause a data
race in the probe. Passing cannot prove FIFO, exclusion or progress. A 30 s
timeout flags a possible hang or slow run.

On 2026-12-17 all three cases passed. A temporary instrumented build
also delayed the first successor after its tail exchange until the second
successor had linked and the owner had observed a tail mismatch.
All 100 trials admitted the first successor before the second and ended
with an empty queue. Spurious CAS failure was reviewed by inspection.

## Challenge 2.24 — Explicit MCS memory orders

On 2026-12-17 the three baseline cases passed. A temporary stress build
also passed 2 × 250000, 4 × 125000 and 6 × 100000 entries. No overlap,
lost increments or stale tail were observed.

GCC 14.2 on x86-64 with `-std=c++20 -O2 -pthread -S -masm=intel`
replaced five memory xchg sites with mov across lock and unlock compared
with a temporary sequentially consistent build of the same algorithm.
The tail exchange and locked compare-exchange remained. These are static
instruction counts, not a throughput measurement.

## Challenge 2.25 — False sharing across MCS nodes

Linux reported 64-byte L1 data cache lines. GCC 14.2 with C++20, -O2 and
-pthread reported a 64-byte hardware destructive interference size.
A temporary harness aligned the start of both four-node arrays to 64 bytes.
Each worker was pinned to a different CPU (0–3) and incremented a shared int
under the lock. Each of seven trials per layout used 100000 warmup and
100000 measured acquisitions per worker. Trial order alternated.

| Node layout | Size / alignment (bytes) | Median million entries/s | Range |
| --- | --- | ---: | --- |
| Original | 16 / 8 | 5.41 | 4.57–5.66 |
| Individually aligned | 64 / 64 | 7.97 | 6.56–8.07 |

All measured counts and final tails passed. This measures throughput for
one workload, without directly counting cache invalidations. The lab source
retains the original layout.

## Challenge 2.26 — Sharing within a node

Each acquisition resets next locally. At most one successor writes the
link before reuse. That write can invalidate a waiter’s cached copy of the
line containing waiting. Splitting the fields avoids this interference but
makes initialization touch two lines. Repeated polling has temporal locality.
Keeping both fields together gives spatial locality during initialization.
The previous benchmark did not measure the split-field layout.

## Challenge 2.27 — Layout predictions

Before measurement, the learner predicted A ≥ B ≥ C (possibly tied) for one
worker, C ≥ B > A for 2, 4 and 6 workers, and B ≥ C > A for 12 workers.
A packs nodes, B isolates nodes and C also separates next from waiting.

Run `make bench-mcs > /tmp/mcs.csv` on Linux with GCC, Python 3 and
64-byte cache lines. The three binaries share [the lock](mcs_lock.hpp)
and the same [measurement harness](mcs_bench.cpp). The regular MCS
test keeps the compact layout. The node array starts on a line boundary.
Each worker uses one node and is pinned round-robin across allowed CPUs.

Each process warms up for 50 ms, counts completed lock/increment/unlock
operations over 200 ms, then times acquisition separately for 200 ms.
The latency pass times each acquisition through the return from lock,
including scheduler delays and final requests draining after the deadline.
The throughput pass also incurs clock overhead outside the critical section.
Every run checks the final increment count and empty queue. Each worker
count runs all six permutations of the three layouts.

Compare layouts within each row. The measurements include timing overhead
and use a different workload from Challenge 2.25. They do not count cache
invalidations. With more workers than CPUs, a preempted successor can
stall the entire FIFO queue, and short trials can be highly variable.

[Raw samples](mcs-layout.csv) from a Ryzen 5 4500U, CPUs 0–5, GCC 14.2 at -O2.
Cells show median entries/s and median trial mean acquisition time in ns.

| Workers | A | B | C |
| ---: | ---: | ---: | ---: |
| 1 | 18,862,088 / 25.6 | 18,852,440 / 25.6 | 18,852,058 / 25.6 |
| 2 | 13,478,220 / 90.5 | 10,661,092 / 119.8 | 11,415,080 / 114.7 |
| 3 | 8,330,572 / 297.2 | 11,589,028 / 227.4 | 12,337,242 / 223.3 |
| 4 | 3,900,030 / 857.3 | 7,623,612 / 581.7 | 5,078,880 / 737.8 |
| 5 | 3,930,665 / 1,246.3 | 6,016,190 / 815.8 | 4,744,358 / 1,041.2 |
| 6 | 3,351,285 / 1,740.3 | 5,860,875 / 1,049.6 | 4,359,270 / 1,290.0 |
| 8 | 62,315 / 146,006.9 | 103,738 / 112,568.8 | 78,495 / 128,047.0 |
| 12 | 16,382 / 5,889,440.2 | 49,855 / 323,761.2 | 11,128 / 526,761.7 |

## Challenge 2.31 — False sharing and operation cost

Prediction before measurement: padding improves both loops. If sharing adds
the same time per increment, the faster volatile loop has the larger relative
slowdown. Compare A/B (volatile) with C/D (relaxed atomic RMW) by elapsed time.

Run on Linux with CPUs 0–5 available, 64-byte cache lines and 8-byte words.

```sh
make bench-sharing > /tmp/sharing.csv
python3 summarize_sharing.py < /tmp/sharing.csv
objdump -Cd -Mintel false_sharing
```

[Source](false_sharing.cpp) and [main run](false-sharing.csv). Each worker
owns one 8-byte counter. A and C use 8-byte strides in one aligned line.
B and D use 64-byte strides. Worker i runs on CPU i. Each worker warms up
for 50000 increments and resets its counter before the start barrier.
Elapsed time covers start barrier completion through final barrier arrival.
All counts were verified after joining. GCC 14.2 at -O2 retained repeated
mov/add/mov for volatile and lock add for relaxed atomic increments.

The table reports median wall time divided by 5 million iterations per
worker (ns), not instruction latency. Aggregate increments/s equal workers
times 1e9 divided by that figure. Ratios and differences use column medians.
The last column compares ratios within each trial.

| Workers | A | B | C | D | A/B | C/D | A−B | C−D | A/B > C/D trials |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0.252 | 0.251 | 4.450 | 4.447 | 1.00 | 1.00 | 0.00 | 0.00 | 3/8 |
| 2 | 7.685 | 0.332 | 16.600 | 4.505 | 23.12 | 3.68 | 7.35 | 12.10 | 8/8 |
| 3 | 10.396 | 0.465 | 27.311 | 8.246 | 22.34 | 3.31 | 9.93 | 19.07 | 8/8 |
| 4 | 14.425 | 1.252 | 40.254 | 4.628 | 11.52 | 8.70 | 13.17 | 35.63 | 4/8 |
| 5 | 19.388 | 0.959 | 56.200 | 6.286 | 20.21 | 8.94 | 18.43 | 49.91 | 6/8 |
| 6 | 25.747 | 1.376 | 66.505 | 6.537 | 18.71 | 10.17 | 24.37 | 59.97 | 6/8 |

The [2-million pilot](false-sharing-pilot.csv) reversed the relative ranking
at two and three workers. With six workers the main B runs ranged from
2.26 to 12.98 ms. The absolute penalty was larger for atomic increments
at all multi-worker counts in both summaries. No coherence events or store
queue occupancy were measured. The layout and operation both matter.

## Challenge 2.32 — Five-lock comparison

Pre-run predictions by throughput: MCS under high contention, Ticket under
low contention (possibly close to MCS), and std::mutex with long critical
sections or oversubscription.

Run on Linux with CPUs 0–5 available. GCC, make and Python 3 are required.

```sh
make bench-locks > /tmp/locks.csv
python3 summarize_locks.py < /tmp/locks.csv
```

The [benchmark](lock_bench.cpp) uses the previously studied TAS loop,
the [TTAS and Ticket implementations](spinlocks.hpp), [MCS](mcs_lock.hpp)
with 64-byte nodes (layout B), and one std::mutex. The TAS loop uses the
same acquisition and release orders as TTAS. Each trial uses a new process.
The [runner](bench_locks.py) rotates the order of locks across five trials.

| Workload | Threads | Outside the lock | Inside the lock |
| --- | ---: | --- | --- |
| high | 6 | No payload | Increment a shared counter |
| low | 6 | Compute on private state | Increment a shared counter |
| long | 6 | No payload | Compute on shared state and increment the counter |
| over | 12 | No payload | Increment a shared counter |

Both compute cases run 8192 dependent shift/XOR/multiply steps per entry.
Each thread is pinned to CPU id modulo six. Every phase has synchronized
start and finish barriers. Each process warms up for 50 ms, then runs
separate 5 s throughput and latency passes. The shared counter is
checked against all workers' entry counts after draining all requests.
A timeout or failed check stops the run.

- Ops/s counts completions observed before the throughput deadline.
- CPU ms is process CPU time in the throughput pass including drain.
  CPU cores is CPU time divided by actual wall time including drain.
- Jain's index is (sum of per-worker completions) squared divided by
  worker count times the sum of squared completions. One means equal
  counts. Zero trials counts trials with at least one worker completing
  no work before the deadline. Neither measure proves FIFO or starvation.
- Wait times span the call to acquire, including preemption. The latency
  pass includes requests that finish after the deadline. The clock read
  after acquisition extends the critical section. P99 pools all acquisitions
  within a trial, so frequent winners have more weight than infrequent ones.
  Max is the longest observed wait per trial.

### Original 200 ms windows

Each cell below is a median of five trial statistics. [Raw data](lock-results.csv)
includes individual counts, wall times and latency sample counts. Measurements
used GCC 14.2 at -O2 and six Ryzen 5 4500U cores. These workloads include
timing overhead and do not simulate a full async runtime.

| Workload | Lock | Ops/s | Mean µs | P99 µs | Max ms | Jain | CPU ms | CPU cores | Zero trials |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| high | TAS | 6,771,795 | 1.139 | 0.513 | 1.25 | 0.9992 | 1191.3 | 5.96 | 0/5 |
| high | TTAS | 8,791,825 | 0.808 | 4.249 | 0.41 | 0.9765 | 1192.1 | 5.96 | 0/5 |
| high | Ticket | 3,263,630 | 1.560 | 2.038 | 0.48 | 1.0000 | 1192.3 | 5.96 | 0/5 |
| high | MCS | 5,358,805 | 1.053 | 1.432 | 0.68 | 1.0000 | 1190.7 | 5.95 | 0/5 |
| high | mutex | 5,101,045 | 1.073 | 10.123 | 0.14 | 1.0000 | 1057.4 | 5.29 | 0/5 |
| low | TAS | 443,460 | 0.142 | 0.301 | 0.02 | 1.0000 | 1193.5 | 5.97 | 0/5 |
| low | TTAS | 443,355 | 0.143 | 0.271 | 0.02 | 1.0000 | 1192.2 | 5.96 | 0/5 |
| low | Ticket | 442,645 | 0.139 | 0.221 | 0.02 | 1.0000 | 1193.8 | 5.97 | 0/5 |
| low | MCS | 442,275 | 0.164 | 0.262 | 0.02 | 1.0000 | 1193.8 | 5.97 | 0/5 |
| low | mutex | 442,000 | 0.158 | 0.681 | 0.04 | 1.0000 | 1192.1 | 5.96 | 0/5 |
| long | TAS | 83,780 | 60.294 | 2034.530 | 11.99 | 0.8532 | 1195.0 | 5.97 | 0/5 |
| long | TTAS | 70,815 | 70.953 | 0.421 | 199.93 | 0.3106 | 1191.8 | 5.96 | 5/5 |
| long | Ticket | 69,055 | 72.484 | 88.046 | 0.25 | 1.0000 | 1195.1 | 5.97 | 0/5 |
| long | MCS | 69,070 | 72.077 | 87.906 | 0.40 | 1.0000 | 1193.2 | 5.96 | 0/5 |
| long | mutex | 90,640 | 81.116 | 0.110 | 114.60 | 0.1667 | 231.5 | 1.16 | 5/5 |
| over | TAS | 3,342,800 | 4.419 | 0.798 | 56.08 | 0.9829 | 1191.6 | 5.96 | 0/5 |
| over | TTAS | 4,305,900 | 3.814 | 5.727 | 41.67 | 0.9346 | 1194.5 | 5.92 | 0/5 |
| over | Ticket | 34,025 | 538.581 | 16256.506 | 32.00 | 0.5186 | 1209.9 | 5.93 | 0/5 |
| over | MCS | 2,010 | 158.065 | 7896.019 | 25.00 | 0.5920 | 1250.5 | 5.90 | 0/5 |
| over | mutex | 5,379,060 | 2.585 | 41.405 | 0.41 | 0.9998 | 1145.3 | 5.73 | 0/5 |

TTAS led high-contention throughput in five trials. Low-contention throughput
medians differed by less than 0.4%. The standard mutex led both remaining
workloads in all trials. Four of five long mutex throughput windows credited
all completions to just one worker. The pooled P99 in the separate latency
pass can obscure rare, long waits. Oversubscribed MCS ranged from 695 to
60115 ops/s. Avoid interpreting its median as a stable slowdown factor.

### Five-second windows

The default now measures throughput for 5 s and latency for another 5 s
per case. A full run covers 100 cases and takes about 17 minutes. The
[5 s CSV](lock-results-5s.csv) adds window_ms, worker_samples and
worker_max_ns. Worker arrays follow thread ID order. Counts come from
the throughput pass. Sample counts and maxima come from the latency
pass. A maximum of zero with no samples means no observation.
The P99 calculation selects the same nearest rank without sorting
the entire sample array. The summary script accepts both CSV formats.

| Workload | Lock | Ops/s | Mean µs | P99 µs | Max ms | Jain | CPU ms | CPU cores | Zero trials |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| high | TAS | 6,830,684.2 | 1.131 | 0.370 | 5.95 | 0.9976 | 29879.2 | 5.98 | 0/5 |
| high | TTAS | 8,938,758.2 | 0.807 | 4.335 | 9.95 | 0.9636 | 29898.5 | 5.98 | 0/5 |
| high | Ticket | 3,125,244.0 | 1.693 | 2.095 | 6.54 | 1.0000 | 29874.9 | 5.97 | 0/5 |
| high | MCS | 5,737,051.4 | 1.069 | 1.442 | 5.00 | 1.0000 | 29921.1 | 5.98 | 0/5 |
| high | mutex | 5,070,661.4 | 1.090 | 10.163 | 3.97 | 0.9999 | 26477.9 | 5.30 | 0/5 |
| low | TAS | 448,007.8 | 0.143 | 0.281 | 0.21 | 1.0000 | 29920.9 | 5.98 | 0/5 |
| low | TTAS | 445,489.8 | 0.142 | 0.280 | 0.27 | 1.0000 | 29909.0 | 5.98 | 0/5 |
| low | Ticket | 445,326.4 | 0.135 | 0.210 | 0.10 | 1.0000 | 29895.0 | 5.98 | 0/5 |
| low | MCS | 445,938.6 | 0.178 | 0.431 | 0.18 | 1.0000 | 29880.9 | 5.98 | 0/5 |
| low | mutex | 445,412.2 | 0.164 | 0.691 | 0.08 | 1.0000 | 29897.0 | 5.98 | 0/5 |
| long | TAS | 86,310.4 | 59.310 | 2023.591 | 19.90 | 0.9430 | 29901.5 | 5.98 | 0/5 |
| long | TTAS | 71,579.6 | 70.859 | 0.354 | 3272.02 | 0.2363 | 29888.8 | 5.98 | 2/5 |
| long | Ticket | 69,532.4 | 71.990 | 86.441 | 5.45 | 1.0000 | 29854.1 | 5.97 | 0/5 |
| long | MCS | 69,990.4 | 72.212 | 86.673 | 12.08 | 1.0000 | 29874.1 | 5.97 | 0/5 |
| long | mutex | 54,531.2 | 154.891 | 3652.032 | 137.42 | 0.5711 | 5992.2 | 1.20 | 0/5 |
| over | TAS | 3,510,298.8 | 4.361 | 0.410 | 120.02 | 0.9978 | 29870.7 | 5.97 | 0/5 |
| over | TTAS | 4,490,844.6 | 3.426 | 5.011 | 68.31 | 0.9890 | 29894.1 | 5.98 | 0/5 |
| over | Ticket | 1,611.4 | 19481.348 | 35120.175 | 40.72 | 0.7594 | 29935.9 | 5.97 | 0/5 |
| over | MCS | 3,086.4 | 12217.661 | 32000.194 | 40.00 | 0.6164 | 29952.9 | 5.98 | 0/5 |
| over | mutex | 5,363,047.4 | 2.580 | 41.336 | 5.46 | 0.9999 | 28783.9 | 5.76 | 0/5 |

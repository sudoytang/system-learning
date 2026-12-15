# Lab 01 — Atomic load/store lost updates

Run `make test` here to build [counter.cpp](counter.cpp) and check all three
cases. Use `make run THREADS=2 ITERATIONS=1` for a single round.

## Review

Assume every worker completes every round. The counter starts at zero.
If a round starts at k, the first barrier ensures every worker has computed
k + 1 before any store. All stores therefore write k + 1. The second barrier
orders those stores before the next round's loads. Atomic coherence prevents
a next-round load from reading an older value. This proves one net increment
per round regardless of scheduling within each phase.

Relaxed accesses keep the counter data-race-free. The barriers supply the
cross-thread ordering. Even sequential consistency permits two loads of k
followed by two stores of k + 1. Without this controlled schedule, the exact
number of lost updates can vary.

## Observed on 2026-12-16

| Workers | Rounds | Without loss | Observed | Lost |
| ---: | ---: | ---: | ---: | ---: |
| 2 | 1000 | 2000 | 1000 | 1000 |
| 4 | 1000 | 4000 | 1000 | 3000 |
| 8 | 10000 | 80000 | 10000 | 70000 |

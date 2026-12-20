# Lab 01 — Future and Poll

## 1.1 — Lazy execution

Calling an async function constructs a future. Polling starts its body.
A wake requests another poll. The future must still check readiness.

## 1.2 — YieldOnce

Implement a single-threaded future using safe standard Rust.
[YieldOnce](../../src/lib.rs) stores one bit across calls. The first poll
sets it, requests a wake and returns Pending. The second returns Ready(()).

Run `cargo test --locked --test yield_once` from the crate root.
The [integration test](../../tests/yield_once.rs) passed. It observed the
wake flag before issuing the second poll manually. Formatting and strict
Clippy checks passed.

## 1.3 — Lost wakeup

Assume one worker, one YieldOnce task and no external wake sources.
Dequeuing the task empties the queue. Ignoring its wake while running
leaves it waiting after Pending, with no event to trigger another poll.

Proposed fix: remember a wake during poll. On Pending, use that flag to
choose between requeueing and waiting. This is a design review only.
The integration test drives both polls manually.

## 1.4 — Wake coalescing

Walkthrough only. Three self-wakes during one poll can share a single
subsequent poll. A notification bit tracks pending scheduling work.
Any event payloads must be preserved separately. After Ready, stale
queue entries must never cause another poll of that future.

## 1.5 — Counting events

Design review only. The producer increments a shared event count before
waking the task. The future reads that count when polled. Even with one
task, three events can arrive before the next poll. Coalescing wakes
preserves the count because each event was recorded at its source.

## 1.6 — Wake before increment

Counterexample by reasoning. With an already registered waker and one
event, the producer wakes the task and pauses. The executor polls it,
reads zero and parks it again. The producer then increments the counter
without another wake. The queue stays empty despite a count of one.
SeqCst permits the load to precede the increment in the total order.

## 1.7 — Waker registration race

Counterexample under SeqCst with one event and an empty waker slot.
The future reads zero. The producer increments the count, finds no
registered waker and exits. The future registers and returns Pending.
No wake was issued.

Register before the deciding load. If that load reads zero, the SeqCst
order places registration before the load, the increment and the producer's
lookup, in that order. The slot stays registered and the executor retains
wakes during poll. An optional initial load skips registration on the
ready path at the cost of an extra load on the slow path.

With independent atomic flags, release stores and acquire loads on
both sides can still allow both loads to read the initial values
(store buffering). This observation depends on the registration protocol.

## 1.8 — Task ownership

The learner identified a strong cycle from Task through Future, event
source and Waker back to Task. Dropping external handles alone cannot
reclaim an intact cycle.

Dropping the completed future breaks the cycle. An externally retained
waker can still keep the task alive. Ignoring wakes for an empty slot
requires that the slot be empty only after completion. If polling takes
the future out temporarily, a running task must still retain notifications.

## 1.9 — One-shot channel design

The learner proposed an optional value from sender to receiver and an
optional waker in the reverse direction. Compare registration followed
by a check with checking and registering under one shared mutex.

### 1.9.1 — Lock scope and ownership

One mutex excludes a send between checking the value and registering
the waker, so no recheck is needed. The learner proposed taking the
waker and waking after unlocking to avoid reentrant lock acquisition.
Taking clears the one-shot registration. Cloning would allow an unlocked
wake but leave the original handle in shared state. Design review only.

### 1.9.2 — Consuming sender

A non-Copy sender moves into send. The compiler rejected reuse with
E0382. This guarantees at most one send per handle, not eventual delivery.

The [implementation](../../src/oneshot.rs) passed the two original [tests](../../tests/oneshot.rs).
A temporary probe polled twice with different wakers. Replacing the last
handle to the old waker ran a destructor calling send under the same mutex.
The probe logged entry into send and timed out after two seconds. The
nested lock attempt explains the hang.

### 1.9.3 — Waker replacement

The receiver clones before locking and drops the replaced handle after
unlocking. An immediately ready poll pays for an unused clone and drop.
The regression test confirmed that the old destructor could send, the
new waker was notified before Pending returned, and the next poll read 42.
All five tests, formatting and strict Clippy passed. Run
`timeout 10s cargo test --locked --test oneshot` to bound a possible hang.

## 1.10 — Race send against the first poll

Assume a fresh channel, one send, one initial poll and no cancellation.
Unlock synchronizes with the next acquisition. If send locks first,
it finds no waker and poll reads 42. Otherwise poll registers before
send takes the waker. Check the flag after both operations finish
because wake runs outside the lock. Every Pending case must then yield 42.

Run `cargo test --locked --test oneshot race_send -- --nocapture`.
A barrier pilot with the sender always spawned observed 1,000 ready
results. Alternating thread roles produced 500 ready without wake and
500 pending with wake in one run. Counts depend on scheduling. The test
asserts allowed outcomes only and cannot prove coverage of all schedules.

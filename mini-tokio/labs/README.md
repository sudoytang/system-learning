# Mini Tokio labs

Lab 01 is complete. Labs 02–13 are proposed outlines.

## Foundations

- 01 · [Future and Poll](01-future-and-poll/README.md) — How do a future and its waker cooperate?

## Future and waker contracts

- 02 · [Pin and Unpin](02-pin-and-unpin/README.md) — When must a future stay at a stable address?
- 03 · [Waker and RawWaker](03-waker-and-raw-waker/README.md) — How does a wake reach the right task?

## Single-threaded runtime and event drivers

- 04 · [Single-threaded executor](04-single-threaded-executor/README.md) — Who drives a future after it returns Pending?
- 05 · [Task scheduling and ready queues](05-task-scheduling-and-ready-queues/README.md) — How can one worker run multiple tasks?
- 06 · [Timer driver](06-timer-driver/README.md) — How can tasks sleep until a deadline?
- 07 · [Linux epoll reactor](07-linux-epoll-reactor/README.md) — How does Linux I/O readiness reach a future?

## Parallel scheduling

- 08 · [Multithreaded executor](08-multithreaded-executor/README.md) — How can several workers share runnable tasks?
- 09 · [Work stealing](09-work-stealing/README.md) — How can idle workers help busy workers?
- 10 · [Atomic task state management](10-atomic-task-state/README.md) — Which task transitions need to be atomic?

## Synchronization, lifecycle and evaluation

- 11 · [Async synchronization primitives](11-async-synchronization/README.md) — How can a task wait for shared resources without blocking a worker?
- 12 · [Cancellation and task lifecycle](12-cancellation-and-task-lifecycle/README.md) — Who releases resources when a task stops early?
- 13 · [Runtime testing and benchmarking](13-runtime-testing-and-benchmarking/README.md) — What can we establish about the finished runtime?

# Mini Tokio

A standalone Rust library for a learner-built runtime. Tokio is a source
reference only. Reserve src/ for the implementation, tests/ for integration
tests and notes/ for design decisions. Run from this directory.

```sh
cargo build --locked
cargo test --locked
cargo fmt --check
cargo clippy --locked --all-targets -- -D warnings
```

## Labs

[Browse the lab outlines](labs/README.md)

| Lab | Topic | Implementation and tests | Status |
| --- | --- | --- | --- |
| 01 | [Future and Poll](labs/01-future-and-poll/README.md) | [YieldOnce](src/lib.rs) · [Test](tests/yield_once.rs) · [OneShot](src/oneshot.rs) · [Tests](tests/oneshot.rs) | Complete |
| 02 | [Pin and Unpin](labs/02-pin-and-unpin/README.md) | — | Planned |
| 03 | [Waker and RawWaker](labs/03-waker-and-raw-waker/README.md) | — | Planned |
| 04 | [Single-threaded executor](labs/04-single-threaded-executor/README.md) | — | Planned |
| 05 | [Task scheduling and ready queues](labs/05-task-scheduling-and-ready-queues/README.md) | — | Planned |
| 06 | [Timer driver](labs/06-timer-driver/README.md) | — | Planned |
| 07 | [Linux epoll reactor](labs/07-linux-epoll-reactor/README.md) | — | Planned |
| 08 | [Multithreaded executor](labs/08-multithreaded-executor/README.md) | — | Planned |
| 09 | [Work stealing](labs/09-work-stealing/README.md) | — | Planned |
| 10 | [Atomic task state management](labs/10-atomic-task-state/README.md) | — | Planned |
| 11 | [Async synchronization primitives](labs/11-async-synchronization/README.md) | — | Planned |
| 12 | [Cancellation and task lifecycle](labs/12-cancellation-and-task-lifecycle/README.md) | — | Planned |
| 13 | [Runtime testing and benchmarking](labs/13-runtime-testing-and-benchmarking/README.md) | — | Planned |

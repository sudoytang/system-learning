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

## Milestones

1. Future and Poll
2. Pin and Unpin
3. Waker and RawWaker
4. Single-threaded executor
5. Task scheduling and ready queues
6. Timer driver
7. Linux epoll reactor
8. Multithreaded executor
9. Work stealing
10. Atomic task state management
11. Async synchronization primitives
12. Cancellation and task lifecycle
13. Runtime testing and benchmarking

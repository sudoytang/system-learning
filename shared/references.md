# References

- [Rust standard library atomics](https://doc.rust-lang.org/std/sync/atomic/) and [C++ working draft](https://eel.is/c++draft/atomics)
- [Rust Future](https://doc.rust-lang.org/std/future/trait.Future.html), [pinning](https://doc.rust-lang.org/std/pin/) and [task APIs](https://doc.rust-lang.org/std/task/)
- [Linux man-pages](https://man7.org/linux/man-pages/) and [kernel source](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/)
- [Tokio source](https://github.com/tokio-rs/tokio) for later design comparisons only

## Deferred tools

| Tool | When to consider it |
| --- | --- |
| [Loom](https://github.com/tokio-rs/loom) | Explore modeled interleavings once a small concurrent test exists. Record exploration bounds. |
| [Miri](https://github.com/rust-lang/miri) | Check executed Rust paths for supported classes of undefined behavior when unsafe code appears. |
| [Criterion](https://github.com/bheisler/criterion.rs) | Benchmark stable workloads after correctness checks. |
| [cargo-nextest](https://nexte.st/) | Manage larger test suites when separate test processes are useful. |
| [tracing](https://github.com/tokio-rs/tracing) | Correlate task events when scheduler diagnostics become necessary. |

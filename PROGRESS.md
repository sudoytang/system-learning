# Progress

- **Stage** — Concurrent Computing 01 passed on 2026-12-16. Mini Tokio remains at scaffold stage.
- **Completed challenges** — [Deterministic lost updates](concurrent-computing/labs/01-interleavings/README.md).
- **Concepts demonstrated** — Separate atomic accesses can lose updates.
  The learner used a reusable barrier to isolate reads and writes across rounds.
- **Concepts requiring review** — Explain which ordering the barrier supplies
  and why stronger atomic ordering alone cannot make a compound operation indivisible.
- **Known issues** — No open Lab 01 defects. Local perf access remains restricted.
- **Next action** — Analyze the [Lab 02 mutual exclusion question](concurrent-computing/labs/02-mutual-exclusion/README.md)
  before writing code.

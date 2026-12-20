# Learning progress

**Paused after Mini Tokio Lab 01.** Concurrent Computing Labs 01 and 02 are complete.
Next: Concurrent Computing Lab 03 (Peterson), pending explicit start.

## Mini Tokio Lab 01

- Reviewed lazy async bodies, executor polling and wake-driven scheduling.
- [Challenge 1.2](mini-tokio/labs/01-future-and-poll/README.md) reviewed.
  YieldOnce passed the two-poll test, formatting and strict Clippy checks.
- Challenge 1.3 reviewed by reasoning. Identified a lost self-wake and
  proposed recording notification during poll. No executor implemented.
- Challenge 1.4 explained conceptually. No scheduler test was run.
- Challenge 1.5 reviewed conceptually. The producer records each event before waking the task.
- Challenge 1.6 reviewed. Constructed a lost wakeup under SeqCst by placing the poll before the increment.
- Challenge 1.7 reviewed by reasoning. Both registration protocols work under SeqCst. Discussed fast-path cost and store buffering.
- Challenge 1.8 reviewed conceptually. Covered cycle cleanup, retained wakers and the condition for ignoring late wakes.
- Challenge 1.9.1 design reviewed. One mutex, take the waker and wake after unlocking.
- Challenge 1.9.3 reviewed. Reentrant send regression, all other tests, formatting and strict Clippy passed.
- Challenge 1.10 passed. Mutex ordering argument reviewed. The alternating-role race observed both allowed outcomes in 1,000 rounds. All six tests and formatting and strict Clippy checks passed.

## Session scope

Resume from the selected lab. Explain the workload and assumptions before
asking questions. Keep exercises focused on that lab. Record optional topics
separately and wait for the learner to request a deeper exploration.
Leave core algorithms to the learner and review their code and reasoning.

## Setup and Lab 01

- Inspected the [Linux environment](docs/environment.md), installed rustfmt
  and Clippy, and verified the Rust scaffold. The crate has no runtime tests.
  Linux event and futex probes passed. Local perf event access was denied.
- [Lab 01 — Lost updates](concurrent-computing/labs/01-interleavings/README.md)
  passed all three cases. Separate relaxed atomic loads and stores preserved
  race freedom but lost updates. Two barrier phases enforced one net increment
  per round. Distinguish a deterministic schedule from arbitrary interleavings.

## Lab 02 — Mutual exclusion

[Lab notes, test commands and results](concurrent-computing/labs/02-mutual-exclusion/README.md)

### Implemented and reviewed

| Challenges | Work and evidence |
| --- | --- |
| 2.1–2.3 | Constructed a check-then-act counterexample and implemented a TAS spinlock protecting a plain counter. |
| 2.4–2.7 | Traced happens-before through a release/acquire handoff. Distinguished reads-from, coherence and synchronization. Reviewed store buffering and the sequentially consistent total-order proof. Compared x86-64 assembly. |
| 2.8–2.9 | Implemented TTAS with relaxed polling, acquire exchange and release unlock. Passed the baseline cases and a 32-worker check. |
| 2.10–2.13 | Discussed randomized backoff, pause, yield and sleep. Analyzed a preempted owner and constructed a TTAS starvation schedule under fair CPU scheduling. No backoff variant was implemented. |
| 2.14–2.16 | Derived FIFO by ticket issuance, relaxed allocation and release/acquire handoff. Only the holder advances the serving number. Verified 8000 ordered entries. Ten temporary synchronized-start runs checked issued tickets against the final load. |
| 2.17–2.21 | Analyzed incomplete links, node lifetime, spurious CAS failure, overwritten expected values and lost wakeups. Implemented sequentially consistent MCS with reusable nodes. A temporary delayed-link test passed 100 trials. |
| 2.22–2.24 | Derived MCS ordering. Tail exchange publishes the node reset and acquires the predecessor or a prior empty-queue release. The next link publishes waiting state. The waiting flag transfers ownership. A failed CAS only compares pointers. Stress checks passed 1.6 million additional entries. GCC replaced five memory xchg sites with mov. |
| 2.25–2.27 | Predicted and measured false sharing across nodes and between fields. Reviewed spatial locality, temporal locality and working sets. |
| 2.28–2.29 | Identified the serialized counter bottleneck. Proposed local accumulation and one locked merge per worker. A parent reduction after join also works because workers write distinct elements and completion synchronizes with join. |
| 2.30–2.31 | Verified that GCC collapsed a plain increment loop. Distinguished volatile access preservation from synchronization. GCC and Clang retained local relaxed atomic increments. AArch64 cross-compilation showed an exclusive retry loop without LSE and LDADD with LSE. Discussed finite store queues and forwarding. |
| 2.32 | Compared TAS, TTAS, Ticket, MCS and std::mutex. Reviewed throughput, CPU time, latency, fairness, oversubscription and pooled P99. |

### Measurement record

All findings below are specific to the tested machine and workloads.
Run `make test`, `make test-ticket` and `make test-mcs` in the Lab 02
directory for correctness checks. The benchmarks are separate targets.

- **MCS layout** — A temporary four-worker test measured 5.41 versus 7.97
  million entries/s for compact and aligned nodes. In the later
  [144 trials](concurrent-computing/labs/02-mutual-exclusion/mcs-layout.csv),
  compact led with two workers and isolated nodes led with four and six.
  Twelve-worker measurements varied widely.
- **False sharing** — Compared volatile and atomic increments across compact
  and padded layouts in a [pilot](concurrent-computing/labs/02-mutual-exclusion/false-sharing-pilot.csv)
  and [main run](concurrent-computing/labs/02-mutual-exclusion/false-sharing.csv)
  of 192 cases each. The absolute penalty was larger for atomic increments
  with multiple workers. Relative rankings varied with the baseline.
- **Five locks** — Both the [200 ms](concurrent-computing/labs/02-mutual-exclusion/lock-results.csv)
  and [5 s](concurrent-computing/labs/02-mutual-exclusion/lock-results-5s.csv)
  runs passed all 100 cases each. TTAS led high contention, low-contention
  results were close, and the mutex led oversubscription. Under long critical
  sections the throughput leader changed from mutex to TAS. The mutex used
  1.20 cores in the longer run and no worker recorded zero completions.
- **[TTAS review](concurrent-computing/labs/02-mutual-exclusion/ttas-results.md)**
  — Frequent winners dominate pooled P99. Under long critical sections,
  two of five long-window throughput trials had a worker with zero completions.
  The separate latency pass recorded some waits near five seconds. Only the
  longer run recorded per-worker sample counts and maximum waits.

### Limits and open questions

- Counts, FIFO traces and timeouts alone cannot prove mutual exclusion,
  ordering or progress. TAS and TTAS offer no starvation guarantee. FIFO
  progress assumes that queued workers run and release their locks.
- Oversubscribed FIFO locks showed severe slowdowns consistent with head-of-line
  blocking. No scheduler trace or cache ownership counters were collected.
  The benchmark does not establish the cause of every delay.
- The volatile baseline varied substantially. Consecutive lock acquisitions
  and ownership transfers were suggested as future measurements.

## Optional discussions outside Lab 02

These were conceptual discussions. No kernel, allocator or runtime code was
implemented. None is a prerequisite for resuming the concurrency roadmap.

- **Linux scheduling** — Distinguished involuntary preemption, voluntary
  blocking and CPU migration. With six CPUs, one owner and five
  non-preemptible spinners can delay all other runnable tasks. An owner
  that sleeps frees its CPU but may depend on a worker unable to run.
- **Kernel locking** — Traced same-CPU interrupt deadlock and reviewed
  non-RT spinlock, BH, IRQ and IRQ-save variants. Checked entry state,
  call chains, sleeping, lock order, event dependencies and object lifetime.
- **Per-CPU data** — An old pointer can refer to another CPU after migration.
  Pinning alone cannot exclude another task on the same CPU. Discussed
  preemption control and Linux this_cpu operations.
- **Storage and allocators** — Compared global, thread-local, per-CPU and
  task-local storage, cache budgets and TCMalloc. Introduced Linux RSEQ
  registration, critical-section descriptors, saved-IP redirection, abort
  handlers and commit points. RSEQ does not roll back prior writes or
  provide general cross-CPU atomicity. This topic was explained only.
- **Mini Tokio** — Discussed starting with a standard mutex for a shared
  ready queue and measuring contention before changing the architecture.
  Worker-local queues and work stealing remain future topics.

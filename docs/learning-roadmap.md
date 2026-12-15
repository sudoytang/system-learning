# Learning roadmap

The numbers refer to the [concurrency labs](../concurrent-computing/README.md)
and [runtime milestones](../mini-tokio/README.md). The pairing suggests review
points. Each track can proceed independently.

| Concurrency | Mini Tokio | Shared review question |
| --- | --- | --- |
| 01–04 | 01–05 | Which interleavings could leave a ready task asleep? |
| 05–06 | 06–07 | When do competing timer and I/O registrations take effect? |
| 07–09 | 08–10 | What publishes task state to another worker, and what progress is guaranteed? |
| 10–11 | 11–12 | Who can still hold a reference after cancellation? |
| 12 | 13 | Which histories were explored, and which assumptions remain untested? |

For each future session, record a prediction, a small reproducible experiment,
the outcome and remaining uncertainty. Update progress after review.

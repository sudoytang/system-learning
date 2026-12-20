# Lab 11 — Async synchronization primitives

**Planned** · [All labs](../README.md)

How can a task wait for shared resources without blocking a worker?

## Outline

1. Design an async mutex and explore semaphore permits.
2. Trace waiter registration, ownership transfer and fairness.
3. Test exclusion and account for permits under contention.

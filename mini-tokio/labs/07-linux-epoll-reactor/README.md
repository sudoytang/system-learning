# Lab 07 — Linux epoll reactor

**Planned** · [All labs](../README.md)

How does Linux I/O readiness reach a future?

## Outline

1. Experiment with nonblocking socket pairs and epoll.
2. Explore stale readiness, WouldBlock and registration lifetime.
3. Demonstrate that a blocked read lets another task make progress.

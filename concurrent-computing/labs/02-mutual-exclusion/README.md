# Lab 02 — Mutual exclusion

## First question

Two workers share an atomic Boolean named busy, initially false. Assume
sequential consistency. Each worker follows the same protocol.

1. Read busy repeatedly until a read returns false.
2. Store true into busy.
3. Enter the critical section.
4. Leave the critical section and store false into busy.

Can both workers be inside the critical section at once? Give a legal
interleaving or explain why none exists. Include the value each read returns.
Treat the read and store as separate steps. Stop before implementing a lock.

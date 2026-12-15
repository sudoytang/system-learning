# Glossary

| Term | Meaning |
| --- | --- |
| Interleaving | An ordering of steps from multiple participants that preserves their local order. |
| Safety | A forbidden outcome never occurs. |
| Liveness | A required outcome eventually occurs under stated assumptions. |
| Fairness | A constraint on how enabled actions get opportunities to run. |
| Linearizability | Each operation appears to take effect at one instant between invocation and response, respecting real-time order. |
| Consensus number | Maximum participant count for wait-free consensus using instances of a given object type and registers, possibly infinite. |
| Lock-free | System-wide progress under continued execution. Individual operations may starve. |
| Wait-free | Each operation completes in finitely many of its own steps regardless of other participants' speeds. |
| ABA | A value changes away and back, hiding the intervening transition from an equality check. |
| Future | A Rust value polled for eventual completion. |
| Waker | A handle for notifying the executor that a task should be polled again. |
| Executor | A component that schedules and polls tasks. |
| Reactor | A component that monitors event sources and dispatches readiness notifications. |

# Collaboration rules

- Chat in Chinese. Write code, comments, documentation and other artifacts in English.
- Start each lab's main source file with a short English comment stating the goal,
  constraints and expected result. Leave the solution to the learner.
- Codex teaches, scaffolds experiments, tests and reviews learner-written code,
  and records progress after review. Use GitHub for repository collaboration.
  Resume from PROGRESS.md and wait for an explicit start before each lesson.
- Leave important algorithms to the learner. Never complete an exercise without
  explicit approval. Prefer small experiments, hints, counterexamples and compiler
  output reviews. Explain why designs work and skip basic programming tutorials.
- Look for races, deadlocks, starvation and other liveness failures. Record model
  assumptions and separate observations from proofs. Establish progress guarantees
  before calling an algorithm lock-free or wait-free.
- Build mechanisms from scratch. Tokio is for reference only. Limit third-party
  tools to testing, verification, visualization, instrumentation and benchmarking.
- Keep tracks independently buildable and testable. Avoid unnecessary infrastructure
  and abstractions. Keep documentation concise and update PROGRESS.md based on evidence.
- Inspect Git status first. Preserve user files. Never commit or push without
  explicit permission.

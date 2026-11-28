# Development Handoff

## Current state

The project is a sequential, multi-address MESI model. `CoherenceManager` handles per-core reads and writes and records bus transactions, including state changes, invalidations, and data. `WorkloadGenerator` produces seeded read/write sequences; `WorkloadExecutor` runs them and records operation results and bus-transaction counts. `InvariantChecker` can check a cache snapshot (or capture one address from the manager) for Modified/Exclusive ownership conflicts, inconsistent Shared copies, and clean cache data that differs from main memory.

The invariant checker is a standalone verification component: workload execution does not currently invoke it automatically. The model uses integer addresses and values; it does not simulate concurrent threads, cache hierarchy or geometry, replacement, cycle timing, or DRAM.

## History from `git log`

The main development line established the simulator in stages:

- `0e5a829` — initial MESI cache verification project.
- `674ec0c` — main-memory component and unit tests.
- `f429789` — coherence manager and transaction history.
- `9da1989` — multi-address coherence support and expanded tests.
- `f4f430f` — automated workload generation and execution history.

The `feature/verification-engine` work added the snapshot-based invariant checker and its unit tests in `d059dc8`. The local `main` and `feature/verification-engine` refs currently point to that commit; `origin/main` points to `13c9324`, before the checker commit. Confirm branch status before integrating or publishing changes.

## Suggested next steps

1. Add workload-level tests that check invariants after operations, including across multiple addresses and seeded sequences; keep invariant checking optional or test-driven rather than silently changing simulator behavior.
2. Add an independent reference model or transition-table-driven tests to compare expected MESI state/data after generated operations.
3. Consider concurrency, cache geometry, or timing only when those are explicit project requirements; they are outside the current model's scope.

## Build and test

From the repository root:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

CMake requires version 3.20 or newer, a C++17 compiler, and GoogleTest installed and discoverable by CMake.

# MESI Cache Verification

A C++17 model and test suite for exploring MESI cache-coherence behavior. The project includes a multi-address coherence simulator, reproducible workload generation and execution history, and a snapshot-based invariant checker.

## Features

- Models the Modified, Exclusive, Shared, and Invalid (MESI) states across multiple cores and integer memory addresses.
- Handles reads, writes, sharing, invalidations, and write-back through a `CoherenceManager`.
- Records coherence bus transactions, including affected core states and data changes.
- Generates seeded read/write workloads and records each operation's result and bus-transaction count.
- Checks cache snapshots for MESI ownership, shared-copy data agreement, and clean-cache consistency with main memory.
- Uses GoogleTest for unit tests covering the cache, simulator, workload tools, transaction history, and invariant checker.

This is a sequential functional model, not a hardware- or cycle-accurate simulator. It does not model concurrent core threads, cache hierarchy or geometry, replacement policies, timing, or DRAM behavior.

## Build and run tests

Requirements: CMake 3.20 or newer, a C++17 compiler, and GoogleTest installed and discoverable by CMake.

Configure, build, and run the test suite from the repository root:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Project layout

- `src/cache/` — cache and cache-line data structures.
- `src/coherence/` — MESI states and coherence manager.
- `src/simulator/` — memory operations, seeded workload generation, and workload execution.
- `src/verification/` — cache snapshots and invariant checks.
- `tests/unit/` — GoogleTest unit tests.
- `DEVELOPMENT.md` — implementation history, current handoff, and suggested next steps.

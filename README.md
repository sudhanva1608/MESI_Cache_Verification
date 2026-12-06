# MESI Cache Verification

A C++17 model and test suite for exploring MESI cache-coherence behavior. It includes a multi-address simulator, cache and coherence statistics, reproducible workloads and scheduling, verification tools, bounded schedule exploration, and automated experiment analysis.

## Features

- Models the Modified, Exclusive, Shared, and Invalid (MESI) states across multiple cores and integer memory addresses.
- Handles reads, writes, sharing, invalidations, and write-back through a `CoherenceManager`.
- Records coherence bus transactions, including affected core states and data changes.
- Tracks per-core and aggregate cache read/write hits and misses, with hit/miss rates.
- Collects coherence traffic, cache invalidation, and memory writeback statistics.
- Provides normalized experiment metrics for cache behavior and coherence activity.
- Generates seeded read/write workloads and records each operation's result and bus-transaction count.
- Supports random, read-intensive, write-intensive, hotspot, private-address, and ping-pong workload patterns, plus sequential, round-robin, and random scheduling.
- `VerifiedExecutor` checks read results against an independent reference model, validates MESI transitions and required invalidations, and checks structural and authoritative data invariants after each operation.
- Verification can target only the accessed address or all addresses tracked so far.
- `ScheduleExplorer` enumerates bounded legal interleavings while preserving each core's program order; `StateSpaceExplorer` checks schedules and reports summary counts, truncation, and failing prefixes.
- `StateSignature` produces canonical signatures of explored cache/memory states and normalizes data in Invalid cache lines.
- Runs automated experiments and exports 26-column CSV metrics through `mesi_experiments`.
- Includes Python tools for validating CSV data, generating statistical summaries, comparing policies, and plotting research figures.
- Uses GoogleTest unit and integration tests for the cache, simulator, workload tools, transaction history, and verification components.

This is a sequential functional model: scheduling simulates interleavings but does not execute simultaneous hardware threads. It is not cycle-accurate and does not model cache hierarchy or geometry, replacement policies, or DRAM behavior.

## Build and run tests

Requirements: CMake 3.20 or newer, a C++17 compiler, and GoogleTest installed and discoverable by CMake.

Configure, build, and run the test suite from the repository root:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the automated experiment executable:

```bash
./build/mesi_experiments
```

The Python analysis tools use packages listed in `requirements.txt`:

```bash
python3 -m pip install -r requirements.txt
python3 scripts/validate_results.py
python3 scripts/analyze_results.py
python3 scripts/compare_policies.py
python3 scripts/plot_results.py
```

## Project layout

- `src/cache/` — cache and cache-line data structures.
- `src/cache/cache_statistics.h` — per-core and aggregate access statistics.
- `src/coherence/` — MESI states and coherence manager.
- `src/coherence/coherence_statistics.h` — bus transaction, invalidation, and writeback counters.
- `src/metrics/` — experiment metrics, metrics collection, and CSV export.
- `src/experiments/` — experiment configurations and runners.
- `src/simulator/` — memory operations, workload patterns, scheduling, generation, and execution.
- `src/verification/` — snapshot capture, invariant and transition checkers, reference model, verified execution, and bounded schedule/state exploration.
- `apps/` — standalone experiment executable.
- `scripts/` — dataset validation, analysis, policy comparison, and visualization.
- `results/` — generated CSV datasets and research plots.
- `tests/` — GoogleTest unit and integration tests.
- `DEVELOPMENT.md` — implementation history, current handoff, and suggested next steps.

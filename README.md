# MESI Cache Verification

A C++17 model and test suite for exploring MESI cache-coherence behavior. It includes a multi-address simulator, cache and coherence statistics, reproducible workloads and scheduling, verification tools, state-deduplicated schedule exploration, and automated experiment analysis.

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
- `DFSExplorer` performs bounded, state-deduplicated depth-first exploration and records distinct terminal-state signatures; comparison tests check terminal equivalence against schedule enumeration.
- Runs automated experiments and exports 26-column CSV metrics through `mesi_experiments`.
- Includes performance experiments across core/address configurations, plus automated verification experiments with invariant, data, and transition violation metrics.
- Provides eight controlled fault models and automated campaigns across core counts, workloads, and scheduling policies; records activation, detection, and detection latency.
- Runs checker-ablation experiments for invariant, data, and transition checkers, individually and in combination, to compare detection effectiveness and flagged operations.
- Includes a `CoverageCollector` for operation, MESI state, requester transition, coherence action, remote transition, and requester cross coverage.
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
./build/mesi_expanded_experiments
./build/mesi_verification_experiments
./build/mesi_fault_campaigns
./build/mesi_checker_ablation
```

The checker-ablation validator checks the generated campaign and ablation datasets:

```bash
python3 scripts/validate_checker_ablation_results.py
```

The pilot covers 432 fault campaigns and emits seven checker configurations per campaign (3,024 observations) to `results/metrics/checker_ablation_results.csv`. The validator expects the fault-campaign dataset at `results/metrics/fault_campaign_results.csv` as well.

The Python analysis tools use packages listed in `requirements.txt`:

```bash
python3 -m pip install -r requirements.txt
python3 scripts/validate_results.py
python3 scripts/analyze_results.py
python3 scripts/compare_policies.py
python3 scripts/plot_results.py
python3 scripts/analyze_expanded_results.py
python3 scripts/compare_expanded_policies.py
python3 scripts/plot_expanded_results.py
```

Generated experiment datasets and figures are stored under `results/metrics/` and `results/plots/`. The regression suite contains 323 C++ tests.

## Project layout

- `src/cache/` — cache and cache-line data structures.
- `src/cache/cache_statistics.h` — per-core and aggregate access statistics.
- `src/coherence/` — MESI states and coherence manager.
- `src/coherence/coherence_statistics.h` — bus transaction, invalidation, and writeback counters.
- `src/metrics/` — experiment, checker-ablation, and coverage metrics; metrics collection and CSV export.
- `src/experiments/` — performance, verification, exploration, and fault-campaign runners.
- `src/coverage/` — functional coverage bins and collector for MESI operations and transitions.
- `src/simulator/` — memory operations, workload patterns, scheduling, generation, and execution.
- `src/verification/` — snapshot capture, invariant and transition checkers, reference model, verified execution, bounded schedule/state exploration including DFS, and controlled fault injection.
- `apps/` — standalone experiment executable.
- `scripts/` — dataset validation, analysis, policy comparison, and visualization.
- `results/` — generated CSV datasets and research plots.
- `docs/architecture/` — system architecture and schedule/state exploration diagrams.
- `tests/` — GoogleTest unit and integration tests.
- `DEVELOPMENT.md` — implementation history, current handoff, and suggested next steps.

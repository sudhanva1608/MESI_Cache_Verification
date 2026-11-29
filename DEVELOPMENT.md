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

## Development Update — 29 November 2026

### Developer: Sudhanva P M

### 1. MESI Coherence Simulator

- Implemented the four MESI states: Modified, Exclusive, Shared and Invalid.
- Implemented MESI state transitions and coherence actions.
- Developed private cache structures and shared main memory.
- Implemented the CoherenceManager for multicore memory operations.
- Added cache invalidation, ownership transfer and state downgrade mechanisms.
- Extended the simulator from single-address to multi-address memory operations.
- Added CPU core ID validation and exception handling.

### 2. Bus Transaction History

Implemented detailed transaction logging for BusRd, BusRdX and BusUpgr operations.

Each transaction records:

- Transaction sequence number
- Requesting CPU core
- Memory address
- Coherence action
- Previous and resulting MESI states
- Previous and resulting data values
- Invalidated CPU cores
- State changes of affected CPU cores

### 3. Automated Workload Generation

Implemented a configurable workload generator supporting:

- Variable CPU core counts
- Configurable operation counts
- Multiple memory addresses
- Configurable read/write probabilities
- Seed-based reproducible workload generation

Added six workload patterns:

1. Random
2. ReadIntensive
3. WriteIntensive
4. Hotspot
5. PrivateAddress
6. PingPong

### 4. Workload Execution

Implemented WorkloadExecutor to execute generated memory operations and maintain execution history.

Each operation record contains:

- Operation sequence number
- CPU core ID
- Operation type
- Memory address
- Write value or read result
- Bus transaction count before and after execution

### 5. Execution Scheduling

Implemented three scheduling policies:

- Sequential
- RoundRobin
- Random

Round-robin and random scheduling preserve the original operation order within each individual CPU core.

Added deterministic seed-based random scheduling for reproducible experiments.

### 6. Simulator Testing

Developed unit and integration tests using GoogleTest.

Testing covers:

- MESI state transitions
- Cache and main memory operations
- Multicore coherence management
- Multi-address isolation
- Bus transaction history
- Workload generation and execution
- Scheduling policies
- Execution reproducibility
- Large-scale workloads containing 10,000 memory operations

**Simulator test status:** 100/100 tests passed.

### 7. Simulator–Verification Engine Integration

Created a dedicated integration branch to combine the simulator with the verification engine developed by the collaborating developer.

Completed:

- Merged both development branches.
- Resolved CMake configuration conflicts.
- Preserved the existing simulator and invariant checker implementations.
- Validated the combined system with 109 passing tests.
- Implemented VerifiedExecutor as an integration layer.
- Implemented VerificationRecord for operation-level verification results.
- Enabled automatic invariant checking after each successfully executed memory operation.
- Added verification history and violation counting.
- Tested automatic verification using large-scale workloads.

The integration maintains separation between the simulator and verification libraries, avoiding circular dependencies.

**Integration test status:** 115 passing tests confirmed. Additional scheduling and constructor validation tests were introduced, with an expected total of 120 tests pending final confirmation.

### 8. Current Repository Status

| Branch | Latest Commit | Status |
|---|---|---|
| feature/mesi-simulator | 5ecb847 | Pushed |
| integration/simulator-verifier | 22e2d6e | Pushed |

Merge checkpoint: `44b3c6c`

Both development branches are synchronized with GitHub. The integration branch has not yet been merged into main.

### 9. Current Limitations

- Memory operations are executed using simulated interleavings rather than simultaneous hardware-level execution.
- Automatic invariant verification currently checks the accessed memory address after each successful operation.
- Complete protocol correctness has not yet been formally established.
- Hardware timing and cache eviction behaviour are not currently modelled.

### 10. Upcoming Development

- Cache hit and miss tracking
- Per-core read/write statistics
- Bus transaction metrics
- Cache invalidation and writeback statistics
- Metrics aggregation
- Experimental CSV export
- Automated experiment execution
- Performance analysis and visualization

Further invariant checker development, fault injection and violation analysis will be handled by the collaborating developer.

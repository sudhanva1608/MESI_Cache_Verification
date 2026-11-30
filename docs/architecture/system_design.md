# System Architecture

## Overview

The project is a sequential C++17 model of multi-core MESI cache coherence. It combines a functional simulator, seeded workload generation and scheduling, access statistics, and an optional verification layer. A memory operation executes synchronously: coherence state changes and invalidations are applied before the operation returns.

The model uses integer addresses and integer values. It is intended for protocol behavior and test development, not as a cycle-accurate or hardware-level simulator.

```text
Memory operations
       |
       v
WorkloadGenerator ---> ExecutionScheduler
                              |
                              v
                    WorkloadExecutor
                              |
                              v
       CoherenceManager <--> per-core Cache(s)
              |              MainMemory
              +--> bus transaction history
              +--> per-core / aggregate statistics

Optional verified execution:
       VerifiedExecutor
         |-- WorkloadExecutor
         |-- ReferenceModel + read/data checks
         |-- InvariantChecker
         `-- ProtocolTransitionChecker
```

## Components

### Cache and coherence model

`src/cache/` contains `Cache`, `CacheLine`, and `CacheStatistics`. Each core has a private cache with one cache line per integer address; this model does not impose capacity, line size, or replacement behavior. The statistics track per-core read/write hits and misses and expose aggregate totals and hit/miss rates.

`src/coherence/` contains the MESI states, transition helpers, and `CoherenceManager`. The manager owns the per-core caches and `MainMemory`. It provides backward-compatible single-address operations and address-based `read` and `write` operations. Its modeled bus actions are:

| Requester state and operation | Modeled action | Result |
|---|---|---|
| Invalid read | `BusRd` | Load data and enter Shared if another valid copy exists; otherwise Exclusive |
| Invalid write | `BusRdX` | Invalidate other valid copies and enter Modified |
| Shared write | `BusUpgr` | Invalidate other valid copies and enter Modified |
| Exclusive or Modified write | None | Update locally and remain Modified |

When a read finds a Modified remote copy, the manager writes its data back to memory and downgrades that copy to Shared. Writes invalidate matching-address copies synchronously. Each bus transaction records its sequence, requester, address, action, state/data changes, and affected or invalidated cores.

### Workload and execution

`src/simulator/` defines memory operations and their execution records. `WorkloadGenerator` creates reproducible workloads from a seed, with Random, ReadIntensive, WriteIntensive, Hotspot, PrivateAddress, and PingPong patterns. `ExecutionScheduler` supports Sequential, RoundRobin, and Random ordering. Round-robin and random schedules preserve the original operation order for each core; random scheduling is seedable.

`WorkloadExecutor` applies operations through `CoherenceManager` and records per-operation read results and bus-transaction counts. These components model ordered interleavings only; they do not run simultaneous processor threads.

### Verification

`src/verification/` implements the optional verified-execution path:

- `ReferenceModel` tracks expected memory values independently of the simulator.
- `DataStateChecker` compares cached values and authoritative memory-visible state to the reference.
- `InvariantChecker` checks MESI ownership exclusivity, Shared-copy agreement, and clean-data consistency.
- `ProtocolTransitionChecker` checks expected bus transaction counts/actions, requester and remote state changes, and invalidation records against before/after snapshots and operation history.
- `VerifiedExecutor` wraps workload execution, captures snapshots, performs these checks, and retains per-operation structural, data, and transition violations.

`VerificationScope::AccessedAddress` (the default) checks the operation's address. `VerificationScope::AllTrackedAddresses` checks the accessed address plus addresses encountered earlier by that verified executor. Verification is synchronous and reports violations in history; it does not roll back simulator operations.

## Data flow

1. A workload is generated, supplied directly, or reordered by an `ExecutionScheduler`.
2. `WorkloadExecutor` (or `VerifiedExecutor`) executes each operation through the `CoherenceManager`.
3. The manager updates cache and memory state, applies required invalidations, updates statistics, and appends any bus transaction record.
4. With `VerifiedExecutor`, the pre-operation snapshot, operation record, transaction history, and post-operation snapshot are checked against the reference model and MESI transition rules.
5. A `VerificationRecord` stores any violations for that operation.

## Build and tests

CMake builds `mesi_coherence` and `mesi_verification`; the latter links against the simulator library. GoogleTest unit and integration tests are built as `mesi_tests`.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The suite covers MESI behavior, transaction history, cache statistics, workload generation and scheduling, reference-model checks, global verification, and protocol transitions.

## Scope and limitations

- Sequential functional execution; no true concurrent cores or event/cycle timing.
- No configurable cache capacity, associativity, line size, replacement, or eviction.
- No multi-level cache hierarchy, modeled interconnect/arbitration, or DRAM behavior.
- Only MESI is implemented; other coherence protocols and formal model checking are not part of the current system.
- Transition and invariant checking provides test-time evidence, not a formal proof of protocol correctness.

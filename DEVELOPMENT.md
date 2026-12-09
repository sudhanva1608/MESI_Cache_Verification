# Development Handoff

## Current state

The project is a sequential, multi-address MESI model. `CoherenceManager` handles per-core reads and writes and records bus transactions, including state changes, invalidations, and data. It also tracks per-core read/write hits and misses and provides aggregate statistics and rates. `WorkloadGenerator` produces seeded workloads and `ExecutionScheduler` provides sequential, round-robin, or random interleavings while preserving each core's operation order. `WorkloadExecutor` runs operations and records results and bus-transaction counts.

`VerifiedExecutor` runs operations and verifies each completed operation. It compares reads and cached data against an independent `ReferenceModel`, checks MESI ownership and shared-copy invariants, and validates expected bus actions, requester/remote states, and invalidation records. Its `VerificationScope` can check just the accessed address or all addresses observed so far. Verification results are retained per operation, with separate structural, data, and transition violations. Plain `WorkloadExecutor` remains available when verification is not needed.

Performance and verification experiment runners execute configured workloads and export CSV metrics. Python scripts validate datasets, calculate descriptive and paired statistics, and generate figures. The verification experiment path reports operation pass/fail and separate structural, data, and transition violation counts.

The verification toolkit includes bounded schedule enumeration and a state-deduplicated `DFSExplorer`. Both use canonical state signatures; DFS tracks visited states, terminal signatures, state-budget truncation, and failing prefixes. Comparison tests check whether the optimized exploration preserves terminal-state equivalence with the schedule-enumeration baseline.

Controlled fault injection and campaign runners exercise eight fault models and compare fault-free controls against fault-enabled executions. Campaign metrics record fault activation, checker-specific violations, first activation/detection operations, and simulated detection latency. The checker-ablation runner evaluates invariant (`I`), data (`D`), and transition (`T`) checkers in all seven non-empty combinations.

`VerifiedExecutor` can optionally collect functional coverage for processor operations, requester states and transitions, coherence actions, remote state transitions, and requester/action/state cross bins. Coverage collection is disabled by default and enabled through its constructor. `printCoverageReport` writes a report to a caller-provided output stream, listing expected bins, hits, missing and unexpected bins, and per-category percentages.

The model uses integer addresses and values. Scheduling simulates interleavings but does not execute concurrent threads; cache hierarchy or geometry, replacement, cycle timing, and DRAM are not modeled.

## History from `git log`

The main development line established the simulator in stages:

- `0e5a829` — initial MESI cache verification project.
- `674ec0c` — main-memory component and unit tests.
- `f429789` — coherence manager and transaction history.
- `9da1989` — multi-address coherence support and expanded tests.
- `f4f430f` — automated workload generation and execution history.
- `5ecb847` — workload patterns, scheduling policies, and integration tests.
- `22e2d6e` — automatic MESI invariant checking through `VerifiedExecutor`.
- `14d63d3` — independent logical-memory reference model.
- `b7313ca` — reference-model read-result verification.
- `fc6b62c` — authoritative cache-data verification integrated with snapshot checks.
- `ebcbd2a` — per-core and aggregate cache access statistics.
- `bbaa530` — all-tracked-address verification and independent protocol-transition checks.
- `5c53dcd` — experiment metrics collection and normalized workload metrics.
- `faeb04a` — bounded systematic schedule exploration and canonical state signatures.
- `730c0b8` — automated experiment execution and CSV metrics export.
- `cb0ae14` — multi-seed analysis, paired comparisons, and research visualization.
- `8637777` — expanded performance studies and automated verification experiments.
- `11a8f3a` — state-deduplicated DFS exploration and terminal-state equivalence checks.
- `8782b62` — architecture documentation and exploration diagrams.

The latest recorded development on `main` is `4bd3475`, which adds checker-ablation experiments on top of the fault-injection and automated fault-campaign work. On `feature/verification-engine`, `85af8a9` added the coverage collector and `b6cae5e` integrated it with `VerifiedExecutor` and added functional coverage reporting.

## Suggested next steps

1. Use the optional coverage collector and report in selected verification or experiment runs, and broaden workload coverage where useful.
2. Extend fault campaigns with additional seeds and configurations to assess how stable the observed detection rates are.
3. Expand state exploration and experimental validation across more operation mixes and core counts, retaining seeds and counterexamples.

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
- Added an independent logical-memory `ReferenceModel` to verify read results.
- Added authoritative cache-data checks against the reference model after each operation, alongside the structural MESI checks.
- Captured each accessed address once and used that snapshot for both structural and data-state verification.

The integration maintains separation between the simulator and verification libraries, avoiding circular dependencies.

**Previous integration test status:** 115/115 tests passed.

**Reported verification test status at `fc6b62c`:** 136/136 tests passed.

### 8. Current Repository Status

| Branch | Latest Commit | Status |
|---|---|---|
| main | 8782b62 | Synchronized with `origin/main` |
| feature/verification-engine | 8782b62 | Synchronized with its remote |

Initial integration checkpoint: `44b3c6c`.

The latest DFS exploration and architecture documentation are synchronized on both local branches and their remotes.

### 9. Current Limitations

- Memory operations are executed using simulated interleavings rather than simultaneous hardware-level execution.
- Automatic structural and authoritative-data verification checks either the accessed address or all tracked addresses, depending on `VerificationScope`.
- Protocol-transition checks provide independent assertions but do not formally establish complete protocol correctness.
- Complete protocol correctness has not yet been formally established.
- Hardware timing and cache eviction behaviour are not currently modelled.

### 10. Upcoming Development

- Bus transaction counters for BusRd, BusRdX, and BusUpgr.
- Cache invalidation and memory writeback metrics.
- Metrics aggregation, experiment automation, and CSV export.
- Further schedule exploration and counterexample analysis.

Simulator metrics, automated experiments and performance analysis will be handled by the simulator developer.

---

## Day 8 — November 30, 2026

### Cache Access Statistics

- Implemented per-core and global cache statistics.
- Added read hit, read miss, write hit and write miss counters.
- Implemented cache hit and miss rate calculations.
- Added weighted global statistics aggregation.
- Implemented 15 additional unit tests.

### Verification Engine Integration

- Integrated independent logical-memory reference model.
- Integrated authoritative cache-data verification.
- Preserved snapshot-based MESI invariant checking.
- Resolved DEVELOPMENT.md and CMakeLists.txt merge conflicts.
- Successfully merged pull request #7 into main.

### Test Results

| Configuration | Passed | Failed |
|---|---:|---:|
| Simulator | 115 | 0 |
| Updated verification integration | 136 | 0 |
| Final combined integration | 151 | 0 |
| Main branch validation | 151 | 0 |

### Repository Checkpoints

- Simulator commit: ebcbd2a
- Integration commit: 1a9f828
- Main merge commit: cd3108d

Day 8 development and integration completed successfully.

---

## Day 9 — December 1, 2026

### Global and Protocol-Transition Verification

- Added `VerificationScope::AllTrackedAddresses` to verify every address encountered by `VerifiedExecutor`; `AccessedAddress` remains the default.
- Added `ProtocolTransitionChecker` to validate expected transaction counts and bus actions, requester and remote MESI state changes, and invalidation records.
- Added global-verification and protocol-transition tests, including malformed invalidation-history cases.
- Added transition violations to per-operation verification records and violation totals.

**Test status at `bbaa530`:** 166/166 tests passed.

### Repository Checkpoint

- Local `main`: `bbaa530` (one commit ahead of `origin/main`).
- `feature/verification-engine`: `bbaa530` (synchronized with `origin/feature/verification-engine`).

---

## Day 9 — December 1, 2026

### Branch Synchronization

- Synchronized simulator branch with the latest main.
- Integrated global address verification.
- Integrated independent MESI protocol transition assertions.
- Established a baseline of 172 passing tests.
- Completed synchronization without merge conflicts.

### Coherence Traffic Statistics

- Implemented CoherenceStatistics structure.
- Added BusRd, BusRdX and BusUpgr counters.
- Implemented total bus transaction calculation.
- Added cache invalidation tracking.
- Added memory writeback tracking.
- Exposed statistics through getCoherenceStatistics().
- Preserved existing MESI protocol behaviour.

### Testing and Validation

- Implemented 17 additional unit tests.
- Validated individual bus transaction counters.
- Validated single and multiple cache invalidations.
- Validated dirty-data writebacks.
- Verified multi-address isolation.
- Cross-checked counters against transaction history.
- Validated large ping-pong and private-address workloads.
- Verified backward compatibility.

### Test Results

| Checkpoint | Passing Tests |
|---|---:|
| Initial synchronized baseline | 172 |
| Basic statistics tests | 177 |
| Advanced statistics tests | 184 |
| Final validation | 189 |

All 189 tests passed before final formatting cleanup.

### Model Limitations

- Traffic metrics represent simulated coherence events.
- Full-value overwrite operations do not write back
  invalidated Modified copies in the current model.
- Physical hardware timing and cache eviction are not modelled.

### Day 10 Objectives

- Implement centralized MetricsCollector.
- Aggregate cache access and coherence traffic statistics.
- Generate structured workload execution summaries.
- Validate metrics consistency across workloads.
## Day 10 — Experiment Metrics Collection and Validation

**Date:** December 2, 2026

### Objectives

- Synchronize the simulator branch with main.
- Implement centralized experiment metrics collection.
- Collect global and per-core cache statistics.
- Collect coherence traffic statistics.
- Implement normalized performance metrics.
- Validate metrics using unit tests and large workloads.

### Implementation

- Added `ExperimentMetrics` to represent independent statistics snapshots.
- Added `MetricsCollector` with a static collection function.
- Added `getCoreCount()` to `CoherenceManager`.
- Reused existing cache and coherence statistics without duplicating counters.
- Implemented bus transactions per access, invalidations per transaction, and writebacks per transaction.
- Added zero-denominator handling.

### Testing Results

| Metric | Result |
|---|---:|
| Baseline tests | 189 |
| New tests | 10 |
| Total passing tests | 199 |
| Failed tests | 0 |

### Workload Validation

| Metric | Private Address | Ping-Pong |
|---|---:|---:|
| CPU cores | 4 | 2 |
| Memory accesses | 10000 | 10000 |
| Cache hits | 9996 | 0 |
| Cache misses | 4 | 10000 |
| Cache hit rate | 99.96% | 0% |
| Bus transactions | 4 | 10000 |
| Invalidations | 0 | 9999 |
| Transactions per access | 0.0004 | 1.0 |

### Design Decisions and Limitations

- Metrics are stored by value to preserve snapshot independence.
- Undefined ratios with zero denominators return 0.0.
- Statistics represent simulated protocol activity rather than physical hardware performance.
- The simulator currently does not model cache capacity, eviction or hardware timing.
- Workload validation uses sequentially executed memory operations.
- Future controlled experiments should use identical core counts when comparing workload patterns.

### Day 11 Objectives (planned at Day 10)

- Implement CSV metrics export.
- Develop automated experiment execution.
- Record experiment configurations and workload parameters.
- Enable reproducible performance comparisons.

---

## Day 11 — December 3, 2026

### Bounded Schedule and State-Space Exploration

- Added `ScheduleExplorer` to enumerate operation interleavings up to a caller-provided schedule limit while preserving each core's program order.
- Added `StateSpaceExplorer` to run bounded schedules through the verification flow and summarize explored, passed, and failed schedules, operation counts, truncation, and counterexample prefixes.
- Added `StateSignature` to capture a canonical representation of per-core positions, tracked addresses, memory/reference values, and cache states/data; payloads of Invalid lines are normalized.
- Exposed the verified executor's reference model as a read-only accessor for exploration support.
- Added unit tests for enumeration, exploration results, signatures, and Invalid-line normalization.

**Test status at `faeb04a`:** 224/224 tests passed.

### Repository Checkpoint

- `feature/verification-engine`: `faeb04a` (one commit ahead of `origin/feature/verification-engine`).
- `main` and `origin/main`: `886650c`.

## Day 11 - Automated Experiment Execution and CSV Export

Date: 3 December 2026

### Objectives

- Implement structured experiment configurations.
- Automate workload execution and metrics collection.
- Export experimental results in CSV format.
- Generate and validate an initial experimental dataset.

### Implementation

- Implemented ExperimentConfiguration.
- Implemented ExperimentRunner.
- Implemented CSVExporter with 26 columns.
- Added CSV escaping and locale-independent numeric formatting.
- Preserved floating-point precision during export.
- Implemented standalone mesi_experiments executable.
- Added file creation and exception handling.
- Integrated the executable into CMake.

### Testing

- Initial regression tests: 224
- Final regression tests: 242
- New tests added: 18
- All 242 tests passed.

### Experimental Configuration

- CPU cores: 2
- Operations per experiment: 10,000
- Memory addresses: 100, 200
- Workload seed: 42
- Scheduling seed: 43
- Workload patterns: 6
- Scheduling policies: 3
- Total experiments: 18
- Total memory operations: 180,000

### Experimental Results

| Workload | Scheduling | Hit Rate | Bus Transactions |
|---|---|---:|---:|
| Random | Sequential | 66.66% | 5029 |
| Random | RoundRobin | 60.76% | 5853 |
| Random | Random | 67.93% | 4822 |
| ReadIntensive | Sequential | 90.80% | 1738 |
| ReadIntensive | RoundRobin | 90.24% | 1851 |
| ReadIntensive | Random | 90.89% | 1719 |
| WriteIntensive | Sequential | 52.71% | 5253 |
| WriteIntensive | RoundRobin | 38.12% | 6829 |
| WriteIntensive | Random | 52.83% | 5217 |
| Hotspot | Sequential | 67.26% | 4917 |
| Hotspot | RoundRobin | 57.41% | 6375 |
| Hotspot | Random | 67.74% | 4852 |
| PrivateAddress | Sequential | 99.98% | 2 |
| PrivateAddress | RoundRobin | 99.98% | 2 |
| PrivateAddress | Random | 99.98% | 2 |
| PingPong | Sequential | 0.00% | 10000 |
| PingPong | RoundRobin | 0.00% | 10000 |
| PingPong | Random | 50.55% | 4945 |

### Preliminary Findings

- PrivateAddress workloads produced identical metrics
  across all scheduling policies.
- Random scheduling reduced PingPong bus transactions
  by 50.55% compared with Sequential scheduling.
- RoundRobin increased coherence traffic in several
  workloads under the selected configuration.
- All 18 experimental records passed numerical
  consistency validation.

### Generated Dataset

results/metrics/experiment_results.csv

### Limitations

- Experiments use a single seed pair.
- Results represent simulated memory operations.
- No physical CPU timing measurements are collected.
- Cache capacity and eviction are not modeled.
- The experiment runner does not yet invoke the
  verification engine.
- Numerical consistency does not prove protocol correctness.
- Results are preliminary and cannot establish universal
  scheduling performance conclusions.

### Day 12 Objectives

- Implement multi-seed experimental execution.
- Develop automated data analysis scripts.
- Generate research-quality graphs.
- Compare workload and scheduling behaviour.
- Calculate statistical summaries across repeated trials.
---

## Day 12 - Multi-Seed Experimental Analysis
Date: 5 December 2026

### Objectives

- Extend experiments to multiple random seeds.
- Implement automated dataset validation.
- Calculate descriptive statistics.
- Perform paired scheduling policy comparisons.
- Generate research figures.
- Record Python dependencies.

### Experimental Configuration

- CPU cores: 2
- Memory addresses: 100, 200
- Operations per experiment: 10,000
- Workload patterns: 6
- Scheduling policies: 3
- Workload seeds: 42, 142, 242, 342, 442
- Scheduling seed: workload seed + 1
- Total experiments: 90
- Total simulated memory operations: 900,000

### Dataset Validation

Implemented scripts/validate_results.py.

Validation includes:

- CSV structure and required columns.
- Unique experiment identifiers.
- Non-negative metric counters.
- Cache access accounting.
- Hit and miss rate consistency.
- Bus transaction accounting.
- Normalized metric consistency.
- Experimental configuration coverage.

Both the original 18-experiment dataset and
the new 90-experiment dataset passed validation.

A deliberately corrupted negative counter was
successfully detected and rejected.

### Statistical Analysis

Implemented scripts/analyze_results.py.

- Grouped experiments by workload and policy.
- Generated 18 statistical groups.
- Calculated arithmetic means.
- Calculated sample standard deviations.
- Included five runs per group.

### Paired Policy Comparison

Implemented scripts/compare_policies.py.

- Baseline policy: Sequential.
- Comparison policies: RoundRobin and Random.
- Matched experiments using workload seeds.
- Generated 12 paired comparisons.
- Included five matched pairs per comparison.
- Calculated comparison-minus-baseline differences.
### Independent Numerical Verification

- Independently recalculated paired means and
  sample standard deviations from raw data.
- Verified all 12 paired comparisons.
- Passed 48 arithmetic mean checks.
- Passed 48 sample standard deviation checks.
- Total numerical checks passed: 96/96.

### Major Experimental Findings

1. PingPong workload:

   Random scheduling achieved a mean hit rate
   of 50.348%, compared with 0% for Sequential
   and RoundRobin scheduling.

   Mean bus transactions decreased from
   10,000 to 4,965.2.

   This represents a 50.348% reduction.

   The paired bus transaction difference was
   -5,034.8 with a sample SD of 44.08.

2. WriteIntensive workload:

   RoundRobin scheduling reduced the mean
   hit rate by 13.96 percentage points
   relative to Sequential scheduling.

   Mean bus transactions increased by 1,547.6.

3. Hotspot workload:

   RoundRobin scheduling reduced the mean
   hit rate by 9.94 percentage points.

   Mean bus transactions increased by 1,488.8.

4. PrivateAddress workload:

   All scheduling policies achieved a mean
   hit rate of 99.98% and two bus transactions.

   No scheduling-dependent differences were
   observed under this configuration.

### Research Visualization

Implemented scripts/plot_results.py.

Generated five research figures:

- Cache hit rate.
- Coherence bus transactions.
- Cache invalidations.
- Memory writebacks.
- Paired bus transaction differences.

Each figure was exported as:

- PNG at 300 DPI.
- Vector PDF.

Error bars represent one sample standard deviation.

All five PDF figures passed preliminary visual
inspection.

### Generated Datasets

- results/metrics/multi_seed_results.csv
- results/metrics/statistical_summary.csv
- results/metrics/paired_comparisons.csv

### Reproducibility

Python dependencies recorded in requirements.txt.

Matplotlib version: 3.11.2
NumPy version: 2.5.5

### Research Limitations

- Experiments are limited to two simulated cores.
- Only two memory addresses are used.
- Five seed pairs provide exploratory results.
- Scheduling models operation interleavings,
  not physical parallel CPU execution.
- No physical execution latency is measured.
- Cache capacity and eviction are not modeled.
- Full-value overwrites may invalidate modified
  copies without writing back the old value.
- Dataset validation does not establish
  MESI protocol correctness.
- Statistical significance has not been tested.
- The experiment runner does not yet integrate
  automatic fault detection.
### Next Development Objectives

- Expand experiments across multiple core counts.
- Evaluate different address-space sizes.
- Integrate verification and fault detection
  into automated experiment execution.
- Collect fault detection effectiveness metrics.
- Strengthen experimental reproducibility.
## Day 13 — December 6, 2026

### Objectives

- Expand experimental coverage across multiple core and address configurations.
- Perform statistical analysis and scalability evaluation.
- Integrate automated verification into the experimental framework.
- Improve experimental reproducibility and dataset validation.

### Expanded Performance Experiments

Experimental configuration:

- Core counts: 2, 4, 8
- Address counts: 8, 16, 32
- Workload patterns: 6
- Scheduling policies: 3
- Random seed pairs: 5
- Operations per experiment: 10,000
- Total experiments: 810
- Total simulated memory operations: 8,100,000

All 810 experimental configurations passed dataset validation.

### Statistical Analysis

- Generated 162 statistical groups.
- Generated 108 paired scheduling policy comparisons.
- Independently validated 2,592 statistical calculations.
- Independently validated 864 paired comparison calculations.
- Total successful numerical checks: 3,456.

### Preliminary Research Findings

- Increasing core count generally increased coherence traffic in the tested random workloads.
- Increasing address count had a comparatively smaller influence in the examined configurations.
- Random scheduling achieved higher mean cache hit rates in several tested configurations.
- Private-address workloads generated minimal coherence traffic.
- PingPong workloads demonstrated the influence of scheduling on cache ownership transfers.

These findings are descriptive and limited to the tested simulation configurations.

### Research Visualization

Generated six research figures in PNG and PDF formats:

- Core count versus cache hit rate.
- Core count versus bus transactions.
- Address count versus cache hit rate.
- Address count versus bus transactions.
- Workload cache hit rate comparison.
- Workload bus transaction comparison.

### Automated Verification Integration

Implemented:

- VerificationMetrics
- VerificationExperimentRunner
- Automated verification experiment application
- Verification CSV export
- Six additional unit tests

The verification framework evaluates structural invariants, data consistency and protocol transitions.

### Pilot Verification Results

- Core counts: 2, 4, 8
- Available addresses: 8
- Workload patterns: 6
- Scheduling policies: 3
- Workload seed: 42
- Scheduling seed: 43
- Verification scope: AllTrackedAddresses
- Total experiments: 54
- Verified operations: 540,000
- Failed operations: 0
- Detected invariant violations: 0
- Detected data violations: 0
- Detected transition violations: 0
- Verification pass rate: 100%
- Total execution time: 14.218 seconds

All verification dataset checks passed.

### Experimental Reproducibility

Separated the experimental applications into:

- mesi_experiments
- mesi_expanded_experiments
- mesi_verification_experiments

All three datasets passed byte-for-byte reproducibility checks in the current development environment.

Original and expanded statistical analysis pipelines were separated and successfully executed.

### Negative Dataset Validation

The dataset validator correctly rejected:

- Duplicate experimental configurations.
- Missing experimental configurations.

The original research datasets remained unchanged.

### Research Limitations

- The simulator models scheduled operation interleavings rather than physical parallel CPU execution.
- Cache capacity, eviction and hardware timing are not modeled.
- Statistical findings are descriptive and do not establish statistical significance.
- The verification pilot uses a single seed pair.
- Zero detected violations do not constitute a formal correctness proof.
- Fault-detection effectiveness remains to be evaluated through fault injection.
- Cross-platform reproducibility has not been evaluated.

### Next Objectives

- Integrate fault-injection mechanisms.
- Evaluate fault-detection rates.
- Measure detection latency in simulated operations.
- Compare verification strategies.
- Expand automated verification experiments.
- Prepare final research results and manuscript.
### Final Regression Testing

- Total C++ tests: 248
- Passed: 248
- Failed: 0
- Test execution time: 3.01 seconds
- Python syntax validation: PASSED

---

## Day 14 — December 6, 2026

### State-Deduplicated DFS Exploration

- Added `DFSExplorer` to explore legal schedules depth-first while preserving each core's program order.
- Reconstructs and verifies each explored prefix, then uses canonical state signatures to skip already visited states.
- Enforces a configurable state budget and reports truncation, duplicate/unique/failed states, maximum depth, and counterexample prefixes.
- Collects unique terminal-state signatures and compares them with the bounded schedule-enumeration baseline to test terminal-state equivalence.
- Added DFS budget, pruning, accounting, repeatability, and equivalence tests.
- Updated the system architecture documentation with the implemented exploration flow and diagrams.

**Current regression status at `8782b62`:** 269/269 C++ tests passed.

### Repository Checkpoint

- Local `main`, `feature/verification-engine`, `origin/main`, and `origin/feature/verification-engine`: `8782b62`.

---

## December 6, 2026 — Fault Campaigns and Checker Ablation

### Controlled Fault Models and Automated Campaigns

- Added eight fault models: skipped invalidation, skipped downgrade, stale read data, skipped writeback, incorrect requester state, incorrect bus action, missing invalidation metadata, and corrupted write data.
- Added `FaultCampaignRunner` and the `mesi_fault_campaigns` application. Each campaign compares a fault-enabled execution with a fault-free control and tracks activation, detection, baseline validity, violation categories, and detection latency.
- The pilot spans 8 fault types × 3 core counts (2, 4, 8) × 6 workload patterns × 3 scheduling policies: 432 campaigns. Each uses 8 addresses, 1,000 operations, workload seed 42, and scheduling seed 43.
- Fault campaign results are written to `results/metrics/fault_campaign_results.csv`.

### Checker Ablation

- Added independent invariant (`I`), data (`D`), and transition (`T`) checker masks, evaluated as all seven non-empty combinations.
- Added `mesi_checker_ablation`, which reruns each campaign while measuring checker-specific detections, flagged operations, and detection latency.
- The 432-campaign pilot produced 3,024 ablation observations with 21 columns in `results/metrics/checker_ablation_results.csv`.
- Added `scripts/validate_checker_ablation_results.py`, which checks the ablation rows against the campaign dataset, verifies checker equivalence and subset monotonicity, and summarizes detection effectiveness and checker-removal effects.
- Pilot validation passed 110,403 checks. Of 432 campaigns, 321 activated a fault. In this pilot, `D+T` and `I+D+T` each detected all 321 activated campaigns; this is a result for the fixed tested configuration, not a general correctness guarantee.

### Recent Commit Sequence and Regression Status

- `6f955cc` — added controlled fault models and directed tests.
- `7ae0caa` — added automated fault campaigns and the 432-campaign pilot.
- `4bd3475` — added checker-ablation metrics, executable, tests, and validated dataset.
- `85af8a9` — added `CoverageCollector`, coverage bins/metrics, and 20 focused unit tests.
- Regression status after the ablation work: 323 C++ tests passed.
- The build listed 323 registered C++ tests at that checkpoint.
## Day 14 - Verification Overhead Analysis

Date: December 9, 2026

### Implementation

- Implemented verification overhead metrics.
- Implemented VerificationOverheadRunner.
- Added baseline, local and global execution modes.
- Implemented balanced execution-mode ordering.
- Added automated benchmark execution and CSV export.
- Added warm-up executions.
- Added numerical dataset validation.
- Added statistical analysis and visualization scripts.
- Added nine overhead-related unit tests.

### Experimental Results

- Unique configurations: 162
- Measured repetitions: 972
- Measured execution runs: 2,916
- Measured memory operations: 29,160,000
- Warm-up operations: 4,860,000
- Total operations: 34,020,000
- Benchmark wall-clock duration: 39.409 seconds
- Local verification violations: 0
- Global verification violations: 0

### Performance Findings

- Mean local slowdown: 5.84x
- Mean global slowdown: 25.53x
- Global verification was slower than local
  verification in 98.87% of paired repetitions.
- Global slowdown increased by approximately
  113.92% from 8 to 32 configured addresses.
- ReadIntensive exhibited the highest mean
  global verification slowdown.

### Validation

- C++ tests passed: 352/352
- Dataset coverage: 972/972
- Numerical checks: 6,804/6,804
- Statistical checks: 3,240/3,240
- Total numerical and statistical checks: 10,044
- Negative validation tests: 4/4
- CSV checksum verification: 3/3

### Visualization

Generated seven research figures in PNG and PDF
formats, producing 14 output files.

### Documentation

- benchmark_environment.md
- verification_overhead_methodology.md
- verification_overhead_findings.md

### Repository Maintenance

- Added build-release/ to .gitignore.
- Added .DS_Store to .gitignore.
- Removed tracked macOS metadata files.

### Limitations

- Timing measurements are environment-dependent.
- Overhead experiments use a single seed pair.
- Statistical findings are descriptive.
- Analysis reproducibility was confirmed using
  preserved benchmark measurements.
- Equivalent fault-detection effectiveness between
  verification scopes has not been established.
- The build listed 323 registered C++ tests at that checkpoint.

---

## December 9, 2026 — MESI Coverage Integration and Reporting

- Added `CoverageReporter` and `printCoverageReport`, which write all six coverage categories to a caller-provided stream. Reports include covered/expected bins, percentages, hit counts, missing bins, unexpected bins, and invalid or unexpected observation totals.
- Integrated optional coverage collection into `VerifiedExecutor`. It records requester operation/state transitions, coherence-action observations from the operation's transaction range, and actual remote cache-state changes. Collection remains disabled by default.
- Added integration tests for disabled-by-default behavior, coverage collection from MESI executions, and a 29-operation workload exercising all expected requester, remote, and cross-coverage bins.
- Latest commit on `feature/verification-engine`: `b6cae5e` — “add MESI functional coverage collection and reporting”.
- The current build registers 347 C++ tests (`ctest --test-dir build -N`).

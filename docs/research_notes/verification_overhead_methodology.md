# Verification Overhead Experimental Methodology

## Objective

Quantify the computational overhead introduced by
automated verification in the MESI cache coherence
simulation framework.

## Execution Modes

1. Baseline execution without automated verification.
2. Local verification of the accessed address.
3. Global verification of all tracked addresses.

## Experimental Configuration

- Core counts: 2, 4, 8
- Address pool sizes: 8, 16, 32
- Workloads: Random, ReadIntensive, WriteIntensive,
  Hotspot, PrivateAddress and PingPong
- Scheduling policies: Sequential, RoundRobin, Random
- Workload seed: 42
- Scheduling seed: 43
- Operations per execution: 10,000
- Measured repetitions per configuration: 6

## Experimental Scale

- Unique configurations: 162
- Paired benchmark repetitions: 972
- Measured execution runs: 2,916
- Measured memory operations: 29,160,000
- Warm-up operations: 4,860,000
- Total memory operations: 34,020,000

## Measurement Procedure

Each execution mode receives an identical scheduled
workload and a fresh simulator instance.

Execution time is measured using std::chrono::steady_clock.

Workload generation, scheduling and simulator
construction are excluded from the timed region.

One warm-up triplet is executed per configuration
before the six measured repetitions.

All six permutations of execution-mode ordering
are used to reduce systematic ordering bias.

## Performance Metrics

Slowdown = Verified execution time / Baseline time

Overhead (%) = (Slowdown - 1) * 100

Throughput = Operations * 1000 / Execution time (ms)

## Statistical Analysis

Arithmetic means and sample standard deviations
are calculated across six measured repetitions
for each experimental configuration.

Aggregated plots combine measurements across
multiple configurations.

Error bars represent mean plus or minus one
sample standard deviation, not confidence intervals.

## Validation

- Dataset coverage: 972/972
- Numerical validation checks: 6,804
- Independent statistical checks: 3,240
- Total numerical and statistical checks: 10,044
- Negative validation tests: 4/4
- Detected local verification violations: 0
- Detected global verification violations: 0

## Reproduction Commands

Run from the repository root.

### Build

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j$(nproc)
```

### Test

```bash
ctest --test-dir build-release --output-on-failure
```

### Execute Benchmark

```bash
./build-release/mesi_overhead_experiments
```

This command overwrites the existing full benchmark
CSV. Preserve the original measurements before
executing a new benchmark.

### Validate Results

```bash
python3 scripts/validate_overhead_results.py
```

### Statistical Analysis

```bash
python3 scripts/analyze_overhead_results.py
```

### Generate Figures

```bash
source .venv/bin/activate
python3 scripts/plot_overhead_results.py
```

## Limitations

Timing measurements are environment-dependent.

Only one workload and scheduling seed pair is used
for the overhead experiments.

Configured address pool size does not necessarily
equal the number of addresses actually accessed.

Zero violations in fault-free experiments do not
establish equivalent fault-detection capabilities
between verification scopes.

The pilot dataset was generated using a temporary
configuration without warm-up executions.
The current executable reproduces the full benchmark
design, not the original pilot configuration.

# Verification Overhead Experimental Findings

## 1. Overall Verification Overhead

| Metric | Local | Global |
|---|---:|---:|
| Mean slowdown | 5.84x | 25.53x |
| Median slowdown | 5.29x | 22.03x |
| Minimum slowdown | 1.60x | 3.09x |
| Maximum slowdown | 10.55x | 89.96x |
| Mean overhead | 483.65% | 2453.30% |
| Mean throughput (ops/s) | 2556659.13 | 1008630.19 |

Baseline mean throughput: 16084738.77 operations/s.

Global verification was slower than local
verification in 961 out of 972 paired repetitions
(98.87%).

## 2. Core Count Scalability

| Cores | Local | Global |
|---|---:|---:|
| 2 | 5.67x | 25.91x |
| 4 | 5.67x | 24.09x |
| 8 | 6.17x | 26.61x |

Increasing the simulated core count from 2 to 8
produced a relatively modest change in aggregated
verification slowdown.

Global slowdown did not increase monotonically
with core count.

## 3. Address Count Scalability

| Addresses | Local | Global |
|---|---:|---:|
| 8 | 6.03x | 16.81x |
| 16 | 5.86x | 23.83x |
| 32 | 5.62x | 35.96x |

Increasing the configured address pool from 8 to 32
increased global slowdown by approximately 113.92%.

Local slowdown decreased by approximately 6.80%.

Address pool size exhibited a stronger observed
association with global slowdown than core count
within the tested configurations.

## 4. Workload-Specific Slowdown

| Workload | Local | Global |
|---|---:|---:|
| Random | 4.97x | 24.16x |
| ReadIntensive | 7.52x | 48.94x |
| WriteIntensive | 4.99x | 23.47x |
| Hotspot | 5.12x | 27.37x |
| PrivateAddress | 8.09x | 24.02x |
| PingPong | 4.33x | 5.25x |

ReadIntensive produced the highest mean global
slowdown.

PrivateAddress produced the highest mean local
slowdown despite having a low absolute execution
time.

PingPong produced the lowest mean slowdown for
both verification scopes.

## 5. Scheduling Policy Comparison

| Policy | Local | Global |
|---|---:|---:|
| Sequential | 5.83x | 25.50x |
| RoundRobin | 5.70x | 25.09x |
| Random | 5.98x | 26.01x |

Scheduling policy exhibited relatively small
differences in aggregated verification slowdown.

RoundRobin produced the lowest observed mean
slowdown for both verification scopes.

## 6. Absolute Execution Time

All values are mean milliseconds per 10,000
memory operations.

| Workload | Baseline | Local | Global |
|---|---:|---:|---:|
| Random | 1.450 | 7.184 | 35.214 |
| ReadIntensive | 0.811 | 6.018 | 39.572 |
| WriteIntensive | 1.332 | 6.665 | 31.691 |
| Hotspot | 1.285 | 6.497 | 34.172 |
| PrivateAddress | 0.232 | 1.832 | 5.453 |
| PingPong | 0.896 | 3.754 | 4.533 |

Relative slowdown alone does not fully describe
the computational cost of verification.

Both absolute execution time and relative slowdown
should be reported.

## 7. Correctness Observations

- Local verification violations: 0
- Global verification violations: 0
- Measured memory operations: 29,160,000

These observations apply to fault-free benchmark
executions and do not establish equivalent
fault-detection capabilities.

## 8. Research Figures

Figures are available in results/plots/overhead/
in both PNG and PDF formats.

- core_count_slowdown
- address_count_slowdown
- workload_slowdown
- scheduling_policy_slowdown
- workload_execution_time
- slowdown_distribution
- workload_throughput

Error bars represent mean plus or minus one sample
standard deviation across the selected records.

## 9. Conclusion

Local verification demonstrated lower computational
overhead than global verification in the tested
benchmark configurations.

Global verification slowdown was particularly
sensitive to the configured address pool size
and workload pattern.

The results demonstrate a computational trade-off
between verification scope and execution performance.

Further fault-detection comparisons are necessary
to evaluate the effectiveness of each scope.

## 10. Interpretation Limitations

These findings are descriptive experimental results.

Aggregated statistics combine multiple configurations.
Percentage changes are approximate and calculated
using rounded reported means.

No statistical significance tests were performed.

The overhead experiments use one fixed workload
and scheduling seed pair.

Results should not be generalized to physical
multicore processor performance.

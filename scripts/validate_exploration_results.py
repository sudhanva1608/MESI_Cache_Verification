import csv
import math

from pathlib import Path
from itertools import product

path = Path("results/metrics/exploration_results.csv")

with path.open(newline="") as file:
    reader = csv.DictReader(file)
    assert len(reader.fieldnames) == 25
    rows = list(reader)

assert len(rows) == 55, "Unexpected experiment count"

patterns = {
    "Independent",
    "SharedReads",
    "ConflictingWrites",
    "Mixed",
    "PingPong",
}

expected_configs = {
    (pattern, cores, n)
    for cores, limit in [(2, 6), (3, 3), (4, 2)]
    for pattern, n in product(
        patterns, range(1, limit + 1)
    )
}

actual_configs = set()
experiment_ids = set()

for row in rows:

    name = row["experiment_id"]

    def integer(key):
        return int(row[key])

    def number(key):
        return float(row[key])

    cores = integer("core_count")
    n = integer("operations_per_core")
    total = integer("total_operations")

    config = (row["workload"], cores, n)

    assert name not in experiment_ids, name
    experiment_ids.add(name)

    assert config not in actual_configs, name
    actual_configs.add(config)

    # CHECK 1 - Workload size.
    assert total == cores * n, name

    # CHECK 2 - Complete exhaustive schedule count.
    expected_schedules = (
        math.factorial(total)
        // math.factorial(n) ** cores
    )

    assert integer("exhaustive_schedules") == \
        expected_schedules, name

    # CHECK 3 - Exhaustive operation accounting.
    assert integer("exhaustive_operations") == \
        expected_schedules * total, name

    # CHECK 4 - DFS state accounting.
    assert integer("dfs_states_visited") == (
        integer("dfs_unique_states")
        + integer("dfs_duplicate_states")
        + integer("dfs_failed_states")
    ), name

    # CHECK 5 - Fault-free verification.
    assert integer("exhaustive_failed_schedules") == 0, name
    assert integer("dfs_failed_states") == 0, name

    # CHECK 6 - Complete exploration.
    assert integer("exhaustive_truncated") == 0, name
    assert integer("dfs_truncated") == 0, name

    # CHECK 7 - Terminal-state equivalence.
    assert integer("terminal_states_equivalent") == 1, name

    assert integer("exhaustive_terminal_states") == \
        integer("dfs_terminal_states"), name

    # CHECK 8 - Operation reduction percentage.
    reduction = (
        1 - integer("dfs_operations")
        / integer("exhaustive_operations")
    ) * 100

    assert math.isclose(
        reduction,
        number("operation_reduction_percent"),
        abs_tol=1e-9
    ), name

    # CHECK 9 - Duplicate-state rate.
    duplicate_rate = (
        integer("dfs_duplicate_states")
        / integer("dfs_states_visited")
    ) * 100

    assert math.isclose(
        duplicate_rate,
        number("duplicate_rate_percent"),
        abs_tol=1e-9
    ), name

    # CHECK 10 - Runtime and speedup.
    exhaustive_time = number("exhaustive_time_ms")
    dfs_time = number("dfs_time_ms")

    assert math.isfinite(exhaustive_time)
    assert math.isfinite(dfs_time)

    assert exhaustive_time >= 0, name
    assert dfs_time > 0, name

    assert math.isclose(
        exhaustive_time / dfs_time,
        number("speedup"),
        rel_tol=1e-9
    ), name

assert actual_configs == expected_configs

print("Dataset validation PASSED")
print(f"Experiments validated: {len(rows)}")
print("Configuration coverage: COMPLETE")
print("Terminal-state equivalence: 55/55")
print("Truncated experiments: 0")
print("Verification failures: 0")
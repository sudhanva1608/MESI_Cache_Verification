import csv
import math

from pathlib import Path
from itertools import product

INPUT_PATH = Path(
    "results/metrics/verification_overhead_results.csv"
)

EXPECTED_COLUMNS = [
    "experiment_id",
    "core_count",
    "address_count",
    "workload",
    "scheduling_policy",
    "workload_seed",
    "scheduling_seed",
    "repetition",
    "operation_count",
    "baseline_time_ms",
    "local_time_ms",
    "global_time_ms",
    "baseline_throughput",
    "local_throughput",
    "global_throughput",
    "local_overhead_percent",
    "global_overhead_percent",
    "local_slowdown",
    "global_slowdown",
    "local_violations",
    "global_violations"
]

CORE_COUNTS = [2, 4, 8]

ADDRESS_COUNTS = [8, 16, 32]

WORKLOADS = [
    "Random",
    "ReadIntensive",
    "WriteIntensive",
    "Hotspot",
    "PrivateAddress",
    "PingPong"
]

POLICIES = [
    "Sequential",
    "RoundRobin",
    "Random"
]

REPETITIONS = range(6)

OPERATION_COUNT = 10000
def load_results(path):

    with path.open("r", newline="") as file:

        reader = csv.DictReader(file)

        if reader.fieldnames != EXPECTED_COLUMNS:
            raise ValueError("Invalid CSV columns")

        rows = list(reader)

    if not rows:
        raise ValueError("Dataset is empty")

    experiment_ids = set()

    for row in rows:

        if None in row:
            raise ValueError("Unexpected extra columns")

        if any(
            value is None or not value.strip()
            for value in row.values()
        ):
            raise ValueError("Missing or empty value")

        experiment_id = row["experiment_id"]

        if experiment_id in experiment_ids:
            raise ValueError(
                f"Duplicate experiment ID: {experiment_id}"
            )

        experiment_ids.add(experiment_id)

    print("CSV structure validation: PASSED")

    return rows
def validate_coverage(rows):

    expected = set(product(
        CORE_COUNTS,
        ADDRESS_COUNTS,
        WORKLOADS,
        POLICIES,
        REPETITIONS
    ))

    actual = set()

    for row in rows:

        key = (
            int(row["core_count"]),
            int(row["address_count"]),
            row["workload"],
            row["scheduling_policy"],
            int(row["repetition"])
        )

        if key in actual:
            raise ValueError(
                f"Duplicate configuration: {key}"
            )

        actual.add(key)

        if int(row["operation_count"]) != OPERATION_COUNT:
            raise ValueError("Invalid operation count")

        if int(row["workload_seed"]) != 42:
            raise ValueError("Invalid workload seed")

        if int(row["scheduling_seed"]) != 43:
            raise ValueError("Invalid scheduling seed")

    if actual != expected:

        missing = expected - actual
        unexpected = actual - expected

        raise ValueError(
            f"Missing: {missing}\n"
            f"Unexpected: {unexpected}"
        )

    print(
        f"Configuration coverage: "
        f"PASSED ({len(actual)}/{len(expected)})"
    )
def validate_metrics(rows):

    checks = 0

    for row in rows:

        experiment_id = row["experiment_id"]

        operations = int(row["operation_count"])

        baseline = float(row["baseline_time_ms"])
        local = float(row["local_time_ms"])
        global_time = float(row["global_time_ms"])

        for value in [baseline, local, global_time]:

            if not math.isfinite(value) or value <= 0:
                raise ValueError(
                    f"Invalid execution time: {experiment_id}"
                )

        expected_metrics = {
            "baseline_throughput": operations * 1000 / baseline,

            "local_throughput": operations * 1000 / local,

            "global_throughput": operations * 1000 / global_time,

            "local_slowdown": local / baseline,

            "global_slowdown": global_time / baseline,

            "local_overhead_percent":
                ((local - baseline) / baseline) * 100,

            "global_overhead_percent":
                ((global_time - baseline) / baseline) * 100
        }

        for metric, expected in expected_metrics.items():

            actual = float(row[metric])

            if not math.isclose(
                actual,
                expected,
                rel_tol=1e-9,
                abs_tol=1e-9
            ):

                raise ValueError(
                    f"{experiment_id}: Invalid {metric}\n"
                    f"Expected: {expected}\n"
                    f"Actual: {actual}"
                )

            checks += 1

    print(
        f"Numerical validation: PASSED "
        f"({checks} checks)"
    )
def validate_violations(rows):

    local_total = 0
    global_total = 0

    for row in rows:

        local = int(row["local_violations"])
        global_count = int(row["global_violations"])

        if local < 0 or global_count < 0:
            raise ValueError(
                "Negative violation count"
            )

        local_total += local
        global_total += global_count

    if local_total != 0 or global_total != 0:

        raise ValueError(
            f"Unexpected verification violations\n"
            f"Local: {local_total}\n"
            f"Global: {global_total}"
        )

    print("Violation validation: PASSED")
    print(f"Local violations: {local_total}")
    print(f"Global violations: {global_total}")


def main():

    rows = load_results(INPUT_PATH)

    validate_coverage(rows)

    validate_metrics(rows)

    validate_violations(rows)

    print("\nAll validation checks PASSED")
    print(f"Total experiments: {len(rows)}")


if __name__ == "__main__":
    main()

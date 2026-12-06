import csv
import math
import argparse
from pathlib import Path
EXPECTED_WORKLOADS = [
    "Random",
    "ReadIntensive",
    "WriteIntensive",
    "Hotspot",
    "PrivateAddress",
    "PingPong"
]

EXPECTED_POLICIES = [
    "Sequential",
    "RoundRobin",
    "Random"
]
EXPECTED_COLUMNS = [
    "experiment_id",
    "workload",
    "scheduling_policy",
    "workload_seed",
    "scheduling_seed",
    "core_count",
    "operation_count",
    "addresses",
    "total_accesses",
    "read_hits",
    "read_misses",
    "write_hits",
    "write_misses",
    "total_hits",
    "total_misses",
    "hit_rate",
    "miss_rate",
    "bus_rd",
    "bus_rdx",
    "bus_upgr",
    "total_bus_transactions",
    "invalidations",
    "writebacks",
    "transactions_per_access",
    "invalidations_per_transaction",
    "writebacks_per_transaction"
]
def load_results(file_path):

    with open(file_path, newline="", encoding="utf-8") as file:

        reader = csv.DictReader(file)

        columns = reader.fieldnames

        rows = list(reader)

    return columns, rows
def validate_structure(columns, rows):

    if columns != EXPECTED_COLUMNS:
        raise ValueError("Invalid CSV columns")

    if not rows:
        raise ValueError("Dataset is empty")

    experiment_ids = set()

    for row in rows:

        if None in row or None in row.values():
            raise ValueError("Malformed CSV row")

        experiment_id = row["experiment_id"]

        if not experiment_id.strip():
            raise ValueError("Empty experiment ID")

        if experiment_id in experiment_ids:
            raise ValueError(
                f"Duplicate experiment ID: {experiment_id}"
            )

        experiment_ids.add(experiment_id)

    print("CSV structure validation PASSED")
def validate_metrics(rows):

    for row in rows:

        experiment_id = row["experiment_id"]

        def n(key):
            return int(row[key])

        def f(key):
            return float(row[key])

        def check(condition, message):

            if not condition:
                raise ValueError(
                    f"{experiment_id}: {message}"
                )
        counter_fields = [
            "operation_count",
            "total_accesses",
            "read_hits",
            "read_misses",
            "write_hits",
            "write_misses",
            "total_hits",
            "total_misses",
            "bus_rd",
            "bus_rdx",
            "bus_upgr",
            "total_bus_transactions",
            "invalidations",
            "writebacks"
        ]

        for field in counter_fields:
            check(
                n(field) >= 0,
                f"Negative counter: {field}"
            )

        check(
            n("core_count") > 0,
            "Invalid core count"
        )
        check(
            n("total_accesses") == n("operation_count"),
            "Incorrect total accesses"
        )

        check(
            n("read_hits") + n("write_hits")
            == n("total_hits"),
            "Incorrect total hits"
        )

        check(
            n("read_misses") + n("write_misses")
            == n("total_misses"),
            "Incorrect total misses"
        )

        check(
            n("total_hits") + n("total_misses")
            == n("total_accesses"),
            "Incorrect access count"
        )
        total_accesses = n("total_accesses")

        expected_hit_rate = (
            n("total_hits") / total_accesses
            if total_accesses > 0 else 0.0
        )

        expected_miss_rate = (
            n("total_misses") / total_accesses
            if total_accesses > 0 else 0.0
        )

        check(
            math.isclose(
                f("hit_rate"),
                expected_hit_rate
            ),
            "Incorrect hit rate"
        )

        check(
            math.isclose(
                f("miss_rate"),
                expected_miss_rate
            ),
            "Incorrect miss rate"
        )
        total_transactions = n("total_bus_transactions")

        check(
            n("bus_rd") + n("bus_rdx") + n("bus_upgr")
            == total_transactions,
            "Incorrect total bus transactions"
        )

        expected_transactions_per_access = (
            total_transactions / total_accesses
            if total_accesses > 0 else 0.0
        )

        check(
            math.isclose(
                f("transactions_per_access"),
                expected_transactions_per_access
            ),
            "Incorrect transactions per access"
        )
        expected_invalidations = (
            n("invalidations") / total_transactions
            if total_transactions > 0 else 0.0
        )

        expected_writebacks = (
            n("writebacks") / total_transactions
            if total_transactions > 0 else 0.0
        )

        check(
            math.isclose(
                f("invalidations_per_transaction"),
                expected_invalidations
            ),
            "Incorrect invalidations per transaction"
        )

        check(
            math.isclose(
                f("writebacks_per_transaction"),
                expected_writebacks
            ),
            "Incorrect writebacks per transaction"
        )

    print("Access metrics validation PASSED")
def validate_coverage(rows, seeds, core_counts, address_counts):

    expected = {
        (
            core_count,
            ";".join(str((i + 1) * 100)
                     for i in range(address_count)),
            workload,
            policy,
            seed,
            seed + 1
        )
        for core_count in core_counts
        for address_count in address_counts
        for seed in seeds
        for workload in EXPECTED_WORKLOADS
        for policy in EXPECTED_POLICIES
    }

    actual = set()

    for row in rows:

        if int(row["operation_count"]) != 10000:
            raise ValueError("Unexpected operation count")

        combination = (
            int(row["core_count"]),
            row["addresses"],
            row["workload"],
            row["scheduling_policy"],
            int(row["workload_seed"]),
            int(row["scheduling_seed"])
        )

        if combination in actual:
            raise ValueError(
                f"Duplicate combination: {combination}"
            )

        actual.add(combination)

    if actual != expected:

        missing = expected - actual
        unexpected = actual - expected

        raise ValueError(
            f"Missing: {missing}, "
            f"Unexpected: {unexpected}"
        )

    print("Experiment coverage validation PASSED")
def main():

    parser = argparse.ArgumentParser(
        description="Validate MESI experiment results"
    )

    parser.add_argument(
        "file",
        type=Path,
        help="Path to the experiment CSV file"
    )

    parser.add_argument(
        "--profile",
        required=True,
        choices=["single-seed", "multi-seed","expanded"]
    )

    args = parser.parse_args()

    if args.profile == "single-seed":
        seeds = [42]
        core_counts = [2]
        address_counts = [2]

    elif args.profile == "multi-seed":
        seeds = [42, 142, 242, 342, 442]
        core_counts = [2]
        address_counts = [2]

    else:
        seeds = [42, 142, 242, 342, 442]
        core_counts = [2, 4, 8]
        address_counts = [8, 16, 32]
    try:
        columns, rows = load_results(args.file)

        validate_structure(columns, rows)
        validate_metrics(rows)
        validate_coverage(rows, seeds, core_counts, address_counts)

        print(f"\nExperiments validated: {len(rows)}")
        print("ALL VALIDATIONS PASSED")

    except (ValueError, OSError) as error:
        print(f"Validation FAILED: {error}")
        return 1

    return 0


if __name__ == "__main__":
	    raise SystemExit(main())

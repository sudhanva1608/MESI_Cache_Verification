import csv
import statistics
from pathlib import Path

INPUT_PATH = Path(
    "results/metrics/expanded_results.csv"
)

OUTPUT_PATH = Path(
    "results/metrics/expanded_paired_comparisons.csv"
)
BASELINE_POLICY = "Sequential"

COMPARISON_POLICIES = [
    "RoundRobin",
    "Random"
]

METRICS = [
    "hit_rate",
    "total_bus_transactions",
    "invalidations",
    "writebacks"
]
def load_results(file_path):

    with open(file_path, newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def index_results(rows):

    indexed = {}

    for row in rows:

        core_count = int(row["core_count"])

        address_count = len(row["addresses"].split(";"))

        key = (
            core_count,
            address_count,
            row["workload"],
            int(row["workload_seed"]),
            row["scheduling_policy"]
        )

        if key in indexed:
            raise ValueError(
                f"Duplicate experiment: {key}"
            )

        indexed[key] = row

    return indexed
def compare_policies(indexed):

    comparisons = []

    configurations = sorted({
        (key[0], key[1], key[2])
        for key in indexed
    })

    seeds = sorted({
        key[3] for key in indexed
    })

    for core_count, address_count, workload in configurations:

        for policy in COMPARISON_POLICIES:

            summary = {
                "core_count": core_count,
                "address_count": address_count,
                "workload": workload,
                "baseline_policy": BASELINE_POLICY,
                "comparison_policy": policy,
                "pair_count": len(seeds)
            }

            for metric in METRICS:

                differences = []

                for seed in seeds:

                    baseline = indexed[
                        (core_count, address_count,
                         workload, seed, BASELINE_POLICY)
                    ]

                    comparison = indexed[
                        (core_count, address_count,
                         workload, seed, policy)
                    ]

                    difference = (
                        float(comparison[metric])
                        - float(baseline[metric])
                    )

                    differences.append(difference)

                summary[f"{metric}_mean_difference"] = (
                    statistics.mean(differences)
                )

                summary[f"{metric}_std_difference"] = (
                    statistics.stdev(differences)
                    if len(differences) > 1 else 0.0
                )

            comparisons.append(summary)

    return comparisons
def export_comparisons(comparisons, file_path):

    fieldnames = [
        "core_count",
        "address_count",
        "workload",
        "baseline_policy",
        "comparison_policy",
        "pair_count"
    ]
    for metric in METRICS:

        fieldnames.append(
            f"{metric}_mean_difference"
        )

        fieldnames.append(
            f"{metric}_std_difference"
        )

    file_path.parent.mkdir(
        parents=True,
        exist_ok=True
    )

    with open(
        file_path,
        "w",
        newline="",
        encoding="utf-8"
    ) as file:

        writer = csv.DictWriter(
            file,
            fieldnames=fieldnames, lineterminator="\n"
        )

        writer.writeheader()
        writer.writerows(comparisons)
def main():

    rows = load_results(INPUT_PATH)

    indexed = index_results(rows)

    comparisons = compare_policies(indexed)

    export_comparisons(comparisons, OUTPUT_PATH)

    print(f"Experiments analyzed: {len(rows)}")
    print(f"Policy comparisons: {len(comparisons)}")
    print(f"Results saved to: {OUTPUT_PATH}")


if __name__ == "__main__":
    main()

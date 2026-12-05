import csv
import statistics
from collections import defaultdict
from pathlib import Path

INPUT_PATH = Path(
    "results/metrics/multi_seed_results.csv"
)

OUTPUT_PATH = Path(
    "results/metrics/statistical_summary.csv"
)

METRICS = [
    "hit_rate",
    "miss_rate",
    "total_bus_transactions",
    "invalidations",
    "writebacks",
    "transactions_per_access",
    "invalidations_per_transaction",
    "writebacks_per_transaction"
]
def load_results(file_path):

    with open(file_path, newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def group_results(rows):

    groups = defaultdict(list)

    for row in rows:

        key = (
            row["workload"],
            row["scheduling_policy"]
        )

        groups[key].append(row)

    return groups
def summarize_groups(groups):

    summaries = []

    for (workload, policy), rows in groups.items():

        summary = {
            "workload": workload,
            "scheduling_policy": policy,
            "run_count": len(rows)
        }

        for metric in METRICS:

            values = [
                float(row[metric])
                for row in rows
            ]

            summary[f"{metric}_mean"] = (
                statistics.mean(values)
            )

            summary[f"{metric}_std"] = (
                statistics.stdev(values)
                if len(values) > 1 else 0.0
            )

        summaries.append(summary)

    return summaries
def export_summary(summaries, file_path):

    fieldnames = [
        "workload",
        "scheduling_policy",
        "run_count"
    ]

    for metric in METRICS:

        fieldnames.append(f"{metric}_mean")
        fieldnames.append(f"{metric}_std")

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
        writer.writerows(summaries)
def main():

    rows = load_results(INPUT_PATH)

    groups = group_results(rows)

    summaries = summarize_groups(groups)

    export_summary(summaries, OUTPUT_PATH)

    print(f"Experiments analyzed: {len(rows)}")
    print(f"Statistical groups: {len(groups)}")
    print(f"Results saved to: {OUTPUT_PATH}")


if __name__ == "__main__":
    main()

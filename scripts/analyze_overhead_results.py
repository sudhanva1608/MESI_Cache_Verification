import csv
import statistics

from pathlib import Path
from collections import defaultdict

INPUT_PATH = Path(
    "results/metrics/verification_overhead_results.csv"
)

OUTPUT_PATH = Path(
    "results/metrics/verification_overhead_summary.csv"
)

METRICS = [
    "baseline_time_ms",
    "local_time_ms",
    "global_time_ms",
    "baseline_throughput",
    "local_throughput",
    "global_throughput",
    "local_overhead_percent",
    "global_overhead_percent",
    "local_slowdown",
    "global_slowdown"
]
def load_groups():

    groups = defaultdict(list)

    with INPUT_PATH.open("r", newline="") as file:

        reader = csv.DictReader(file)

        for row in reader:

            key = (
                int(row["core_count"]),
                int(row["address_count"]),
                row["workload"],
                row["scheduling_policy"]
            )

            groups[key].append(row)

    if len(groups) != 162:
        raise ValueError("Unexpected number of groups")

    for key, rows in groups.items():

        repetitions = sorted(
            int(row["repetition"]) for row in rows
        )

        if repetitions != list(range(6)):
            raise ValueError(
                f"Invalid repetitions for {key}"
            )

    print(f"Configuration groups: {len(groups)}")

    return groups
def calculate_statistics(groups):

    summary = []

    for key, rows in sorted(groups.items()):

        core_count, address_count, workload, policy = key

        result = {
            "core_count": core_count,
            "address_count": address_count,
            "workload": workload,
            "scheduling_policy": policy,
            "repetitions": len(rows)
        }

        for metric in METRICS:

            values = [
                float(row[metric]) for row in rows
            ]

            result[f"{metric}_mean"] = (
                statistics.mean(values)
            )

            result[f"{metric}_std"] = (
                statistics.stdev(values)
            )

        summary.append(result)

    print(f"Statistical summaries: {len(summary)}")

    return summary
def export_summary(summary):

    OUTPUT_PATH.parent.mkdir(
        parents=True,
        exist_ok=True
    )

    fields = [
        "core_count",
        "address_count",
        "workload",
        "scheduling_policy",
        "repetitions"
    ]

    for metric in METRICS:

        fields.append(f"{metric}_mean")
        fields.append(f"{metric}_std")

    with OUTPUT_PATH.open("w", newline="") as file:

        writer = csv.DictWriter(
            file,
            fieldnames=fields,
            lineterminator="\n"
        )

        writer.writeheader()
        writer.writerows(summary)

    print(f"Summary saved to: {OUTPUT_PATH}")


def main():

    groups = load_groups()

    summary = calculate_statistics(groups)

    export_summary(summary)


if __name__ == "__main__":
    main()

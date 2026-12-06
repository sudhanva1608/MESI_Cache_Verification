import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import numpy as np


INPUT_PATH = Path(
    "results/metrics/expanded_statistical_summary.csv"
)

OUTPUT_DIR = Path(
    "results/plots/expanded"
)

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

COLORS = [
    "#4477AA",
    "#EE7733",
    "#228833"
]

plt.rcParams.update({
    "font.size": 11,
    "axes.labelsize": 12,
    "axes.titlesize": 13,
    "legend.fontsize": 10,
    "figure.dpi": 150,
    "savefig.dpi": 300
})
def load_summary(file_path):

    indexed = {}

    with open(file_path, newline="", encoding="utf-8") as file:

        reader = csv.DictReader(file)

        for row in reader:

            key = (
                int(row["core_count"]),
                int(row["address_count"]),
                row["workload"],
                row["scheduling_policy"]
            )

            if key in indexed:
                raise ValueError(
                    f"Duplicate statistical group: {key}"
                )

            indexed[key] = row

    return indexed
def plot_scalability(
    indexed,
    dimension,
    fixed_value,
    workload,
    metric,
    ylabel,
    title,
    filename,
    scale=1.0
):

    if dimension == "cores":
        x_values = CORE_COUNTS
        xlabel = "Number of cores"

    elif dimension == "addresses":
        x_values = ADDRESS_COUNTS
        xlabel = "Number of addresses"

    else:
        raise ValueError("Invalid scalability dimension")

    fig, ax = plt.subplots(figsize=(8, 5))

    markers = ["o", "s", "^"]

    for i, policy in enumerate(POLICIES):

        means = []
        deviations = []

        for value in x_values:

            if dimension == "cores":
                key = (
                    value, fixed_value,
                    workload, policy
                )

            else:
                key = (
                    fixed_value, value,
                    workload, policy
                )

            row = indexed[key]

            means.append(
                float(row[f"{metric}_mean"]) * scale
            )

            deviations.append(
                float(row[f"{metric}_std"]) * scale
            )

        ax.errorbar(
            x_values,
            means,
            yerr=deviations,
            label=policy,
            color=COLORS[i],
            marker=markers[i],
            linewidth=2,
            markersize=6,
            capsize=4
        )

    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.set_xticks(x_values)
    ax.set_ylim(bottom=0)
    ax.legend()
    ax.grid(alpha=0.25)

    fig.tight_layout()

    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True
    )

    fig.savefig(OUTPUT_DIR / f"{filename}.png")
    fig.savefig(OUTPUT_DIR / f"{filename}.pdf")

    plt.close(fig)

    print(f"Generated: {filename}")
def plot_workload_comparison(
    indexed,
    core_count,
    address_count,
    metric,
    ylabel,
    title,
    filename,
    scale=1.0
):

    x = np.arange(len(WORKLOADS))

    width = 0.25

    fig, ax = plt.subplots(figsize=(11, 5))

    for i, policy in enumerate(POLICIES):

        means = []
        deviations = []

        for workload in WORKLOADS:

            key = (
                core_count,
                address_count,
                workload,
                policy
            )

            row = indexed[key]

            means.append(
                float(row[f"{metric}_mean"]) * scale
            )

            deviations.append(
                float(row[f"{metric}_std"]) * scale
            )

        ax.bar(
            x + (i - 1) * width,
            means,
            width,
            yerr=deviations,
            label=policy,
            color=COLORS[i],
            capsize=3,
            edgecolor="black",
            linewidth=0.5
        )

    ax.set_xlabel("Workload")
    ax.set_ylabel(ylabel)
    ax.set_title(title)

    ax.set_xticks(x)
    ax.set_xticklabels(WORKLOADS, rotation=15)

    ax.set_ylim(bottom=0)
    ax.legend(
     loc="upper left",
     bbox_to_anchor=(1.01, 1)
    )
    ax.grid(axis="y", alpha=0.25)
    ax.set_axisbelow(True)

    fig.tight_layout()

    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True
    )

    fig.savefig(OUTPUT_DIR / f"{filename}.png")
    fig.savefig(OUTPUT_DIR / f"{filename}.pdf")

    plt.close(fig)

    print(f"Generated: {filename}")
def main():

    indexed = load_summary(INPUT_PATH)

    plot_scalability(
        indexed,
        "cores",
        16,
        "Random",
        "hit_rate",
        "Cache Hit Rate (%)",
        "Impact of Core Count on Cache Hit Rate",
        "core_count_hit_rate",
        scale=100
    )

    plot_scalability(
        indexed,
        "cores",
        16,
        "Random",
        "total_bus_transactions",
        "Bus Transactions",
        "Impact of Core Count on Bus Transactions",
        "core_count_bus_transactions"
    )

    plot_scalability(
        indexed,
        "addresses",
        4,
        "Random",
        "hit_rate",
        "Cache Hit Rate (%)",
        "Impact of Address Count on Cache Hit Rate",
        "address_count_hit_rate",
        scale=100
    )

    plot_scalability(
        indexed,
        "addresses",
        4,
        "Random",
        "total_bus_transactions",
        "Bus Transactions",
        "Impact of Address Count on Bus Transactions",
        "address_count_bus_transactions"
    )

    plot_workload_comparison(
        indexed,
        8,
        32,
        "hit_rate",
        "Cache Hit Rate (%)",
        "Cache Hit Rate Across Workloads",
        "workload_hit_rate",
        scale=100
    )

    plot_workload_comparison(
        indexed,
        8,
        32,
        "total_bus_transactions",
        "Bus Transactions",
        "Coherence Bus Traffic Across Workloads",
        "workload_bus_transactions"
    )

    print("\nAll expanded figures generated successfully")


if __name__ == "__main__":
    main()

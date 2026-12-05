import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import numpy as np

SUMMARY_PATH = Path(
    "results/metrics/statistical_summary.csv"
)

PAIRED_PATH = Path(
    "results/metrics/paired_comparisons.csv"
)

OUTPUT_DIR = Path("results/plots")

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
def load_summary():

    with open(
        SUMMARY_PATH,
        newline="",
        encoding="utf-8"
    ) as file:

        rows = list(csv.DictReader(file))

    return {
        (row["workload"], row["scheduling_policy"]): row
        for row in rows
    }


def plot_metric(
    indexed,
    metric,
    ylabel,
    title,
    filename,
    scale=1.0
):

    x = np.arange(len(WORKLOADS))

    width = 0.25

    fig, ax = plt.subplots(figsize=(10, 5))

    for i, policy in enumerate(POLICIES):

        means = [
            float(indexed[(w, policy)][f"{metric}_mean"])
            * scale
            for w in WORKLOADS
        ]

        deviations = [
            float(indexed[(w, policy)][f"{metric}_std"])
            * scale
            for w in WORKLOADS
        ]

        ax.bar(
            x + (i - 1) * width,
            means,
            width,
            yerr=deviations,
            capsize=3,
            label=policy,
            color=COLORS[i],
            edgecolor="black",
            linewidth=0.5
        )

    ax.set_ylabel(ylabel)
    ax.set_title(title)

    ax.set_xticks(x)
    ax.set_xticklabels(
        WORKLOADS,
        rotation=20,
        ha="right"
    )

    ax.legend()
    ax.grid(axis="y", alpha=0.25)
    ax.set_axisbelow(True)
    ax.set_ylim(bottom=0)

    fig.tight_layout()

    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True
    )

    fig.savefig(OUTPUT_DIR / f"{filename}.png")
    fig.savefig(OUTPUT_DIR / f"{filename}.pdf")

    plt.close(fig)

    print(f"Generated: {filename}")
def plot_paired_differences():

    with open(
        PAIRED_PATH,
        newline="",
        encoding="utf-8"
    ) as file:

        rows = list(csv.DictReader(file))

    indexed = {
        (row["workload"], row["comparison_policy"]): row
        for row in rows
    }

    x = np.arange(len(WORKLOADS))

    width = 0.35

    fig, ax = plt.subplots(figsize=(10, 5))

    for i, policy in enumerate(["RoundRobin", "Random"]):

        means = [
            float(
                indexed[(w, policy)]
                ["total_bus_transactions_mean_difference"]
            )
            for w in WORKLOADS
        ]

        deviations = [
            float(
                indexed[(w, policy)]
                ["total_bus_transactions_std_difference"]
            )
            for w in WORKLOADS
        ]

        ax.bar(
            x + (i - 0.5) * width,
            means,
            width,
            yerr=deviations,
            capsize=3,
            label=f"{policy} vs Sequential",
            color=COLORS[i + 1],
            edgecolor="black",
            linewidth=0.5
        )

    ax.axhline(0, color="black", linewidth=1)

    ax.set_ylabel("Difference in bus transactions")

    ax.set_title(
        "Paired Scheduling Comparison (Mean ± SD)"
    )

    ax.set_xticks(x)

    ax.set_xticklabels(
        WORKLOADS,
        rotation=20,
        ha="right"
    )

    ax.legend()
    ax.grid(axis="y", alpha=0.25)
    ax.set_axisbelow(True)

    fig.tight_layout()

    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True
    )

    fig.savefig(
        OUTPUT_DIR / "paired_bus_differences.png"
    )

    fig.savefig(
        OUTPUT_DIR / "paired_bus_differences.pdf"
    )

    plt.close(fig)

    print("Generated: paired_bus_differences")
def main():

    indexed = load_summary()

    plot_metric(
        indexed,
        "hit_rate",
        "Cache hit rate (%)",
        "Cache Hit Rate (Mean ± SD)",
        "cache_hit_rate",
        scale=100
    )

    plot_metric(
        indexed,
        "total_bus_transactions",
        "Bus transactions",
        "Coherence Bus Traffic (Mean ± SD)",
        "bus_transactions"
    )

    plot_metric(
        indexed,
        "invalidations",
        "Number of invalidations",
        "Cache Invalidations (Mean ± SD)",
        "invalidations"
    )

    plot_metric(
        indexed,
        "writebacks",
        "Number of writebacks",
        "Memory Writebacks (Mean ± SD)",
        "writebacks"
    )

    plot_paired_differences()

    print("\nAll research figures generated successfully.")


if __name__ == "__main__":
    main()

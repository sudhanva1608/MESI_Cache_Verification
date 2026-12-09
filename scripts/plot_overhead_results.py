import csv
import statistics

from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import numpy as np

INPUT_PATH = Path(
    "results/metrics/verification_overhead_results.csv"
)

OUTPUT_DIR = Path(
    "results/plots/overhead"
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

COLORS = {
    "baseline": "#64748B",
    "local": "#4477AA",
    "global": "#EE7733"
}

plt.rcParams.update({
    "font.size": 11,
    "axes.labelsize": 12,
    "axes.titlesize": 13,
    "legend.fontsize": 10,
    "figure.dpi": 150,
    "savefig.dpi": 300
})
def load_results():

    with INPUT_PATH.open("r", newline="") as file:

        rows = list(csv.DictReader(file))

    if len(rows) != 972:
        raise ValueError("Unexpected dataset size")

    return rows


def calculate_stats(rows, metric):

    values = [
        float(row[metric]) for row in rows
    ]

    return (
        statistics.mean(values),
        statistics.stdev(values)
    )


def save_figure(fig, filename):

    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True
    )

    fig.tight_layout()

    fig.savefig(
        OUTPUT_DIR / f"{filename}.png",
        bbox_inches="tight"
    )

    fig.savefig(
        OUTPUT_DIR / f"{filename}.pdf",
        bbox_inches="tight"
    )

    plt.close(fig)

    print(f"Generated: {filename}")
def plot_scalability(rows, parameter, values,
                     xlabel, filename):

    fig, ax = plt.subplots(figsize=(7, 4.5))

    for scope in ["local", "global"]:

        means = []
        deviations = []

        for value in values:

            selected = [
                row for row in rows
                if int(row[parameter]) == value
            ]

            mean, std = calculate_stats(
                selected,
                f"{scope}_slowdown"
            )

            means.append(mean)
            deviations.append(std)

        ax.errorbar(
            values,
            means,
            yerr=deviations,
            marker="o",
            linewidth=2,
            capsize=4,
            color=COLORS[scope],
            label=scope.capitalize()
        )

    ax.set_xlabel(xlabel)
    ax.set_ylabel("Execution slowdown (×)")
    ax.set_xticks(values)

    ax.axhline(
        y=1,
        color=COLORS["baseline"],
        linestyle="--",
        label="Baseline"
    )

    ax.set_ylim(bottom=0)
    ax.grid(axis="y", alpha=0.25)
    ax.legend()

    save_figure(fig, filename)
def plot_comparison(rows, parameter, categories,
                    xlabel, filename):

    fig, ax = plt.subplots(figsize=(9, 5))

    x = np.arange(len(categories))

    width = 0.35

    for i, scope in enumerate(["local", "global"]):

        means = []
        deviations = []

        for category in categories:

            selected = [
                row for row in rows
                if row[parameter] == category
            ]

            mean, std = calculate_stats(
                selected,
                f"{scope}_slowdown"
            )

            means.append(mean)
            deviations.append(std)

        ax.bar(
            x + (i - 0.5) * width,
            means,
            width,
            yerr=deviations,
            capsize=4,
            color=COLORS[scope],
            label=scope.capitalize()
        )

    ax.set_xlabel(xlabel)
    ax.set_ylabel("Execution slowdown (×)")

    ax.set_xticks(x)
    ax.set_xticklabels(
        categories,
        rotation=20,
        ha="right"
    )

    ax.axhline(
        y=1,
        color=COLORS["baseline"],
        linestyle="--",
        label="Baseline"
    )

    ax.set_ylim(bottom=0)
    ax.grid(axis="y", alpha=0.25)
    ax.legend()

    save_figure(fig, filename)
def plot_execution_time(rows):

    fig, ax = plt.subplots(figsize=(10, 5))

    x = np.arange(len(WORKLOADS))

    width = 0.25

    for i, scope in enumerate(
        ["baseline", "local", "global"]
    ):

        means = []
        deviations = []

        for workload in WORKLOADS:

            selected = [
                row for row in rows
                if row["workload"] == workload
            ]

            mean, std = calculate_stats(
                selected,
                f"{scope}_time_ms"
            )

            means.append(mean)
            deviations.append(std)

        ax.bar(
            x + (i - 1) * width,
            means,
            width,
            yerr=deviations,
            capsize=3,
            color=COLORS[scope],
            label=scope.capitalize()
        )

    ax.set_xlabel("Workload pattern")
    ax.set_ylabel("Execution time (ms)")

    ax.set_xticks(x)

    ax.set_xticklabels(
        WORKLOADS,
        rotation=20,
        ha="right"
    )

    ax.set_ylim(bottom=0)
    ax.grid(axis="y", alpha=0.25)
    ax.legend()

    save_figure(fig, "workload_execution_time")
def plot_slowdown_distribution(rows):

    fig, ax = plt.subplots(figsize=(7, 5))

    scopes = ["local", "global"]

    values = [
        [
            float(row[f"{scope}_slowdown"])
            for row in rows
        ]
        for scope in scopes
    ]

    boxes = ax.boxplot(
        values,
        tick_labels=["Local", "Global"],
        patch_artist=True,
        showmeans=True,
        widths=0.5
    )

    for box, scope in zip(boxes["boxes"], scopes):

        box.set_facecolor(COLORS[scope])
        box.set_alpha(0.7)

    ax.set_ylabel("Execution slowdown (×)")
    ax.set_xlabel("Verification scope")

    ax.axhline(
        y=1,
        color=COLORS["baseline"],
        linestyle="--",
        label="Baseline"
    )

    ax.set_ylim(bottom=0)
    ax.grid(axis="y", alpha=0.25)
    ax.legend()

    save_figure(fig, "slowdown_distribution")
def plot_throughput(rows):

    fig, ax = plt.subplots(figsize=(10, 5))

    x = np.arange(len(WORKLOADS))

    width = 0.25

    for i, scope in enumerate(
        ["baseline", "local", "global"]
    ):

        means = []
        deviations = []

        for workload in WORKLOADS:

            selected = [
                row for row in rows
                if row["workload"] == workload
            ]

            mean, std = calculate_stats(
                selected,
                f"{scope}_throughput"
            )

            means.append(mean / 1_000_000)
            deviations.append(std / 1_000_000)

        ax.bar(
            x + (i - 1) * width,
            means,
            width,
            yerr=deviations,
            capsize=3,
            color=COLORS[scope],
            label=scope.capitalize()
        )

    ax.set_xlabel("Workload pattern")
    ax.set_ylabel("Throughput (million operations/s)")

    ax.set_xticks(x)

    ax.set_xticklabels(
        WORKLOADS,
        rotation=20,
        ha="right"
    )

    ax.set_ylim(bottom=0)
    ax.grid(axis="y", alpha=0.25)
    ax.legend()

    save_figure(fig, "workload_throughput")
def main():

    rows = load_results()

    print(f"Loaded {len(rows)} benchmark records")

    plot_scalability(
        rows,
        "core_count",
        CORE_COUNTS,
        "Number of cores",
        "core_count_slowdown"
    )

    plot_scalability(
        rows,
        "address_count",
        ADDRESS_COUNTS,
        "Address pool size",
        "address_count_slowdown"
    )

    plot_comparison(
        rows,
        "workload",
        WORKLOADS,
        "Workload pattern",
        "workload_slowdown"
    )

    plot_comparison(
        rows,
        "scheduling_policy",
        POLICIES,
        "Scheduling policy",
        "scheduling_policy_slowdown"
    )

    plot_execution_time(rows)

    plot_slowdown_distribution(rows)

    plot_throughput(rows)

    print("\nAll overhead graphs generated successfully")
    print(f"Output directory: {OUTPUT_DIR}")


if __name__ == "__main__":
    main()

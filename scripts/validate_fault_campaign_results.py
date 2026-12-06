import csv
import itertools
from pathlib import Path
from collections import Counter

PATH = Path("results/metrics/fault_campaign_results.csv")

FAULTS = [
    "SkipInvalidation",
    "SkipDowngrade",
    "StaleReadData",
    "SkipWriteback",
    "IncorrectRequesterState",
    "IncorrectBusAction",
    "MissingInvalidationMetadata",
    "CorruptWriteData",
]

CORES = [2, 4, 8]

WORKLOADS = [
    "Random",
    "ReadIntensive",
    "WriteIntensive",
    "Hotspot",
    "PrivateAddress",
    "PingPong",
]

SCHEDULERS = [
    "Sequential",
    "RoundRobin",
    "Random",
]

EXPECTED_ROWS = 432
EXPECTED_COLUMNS = 28
EXPECTED_OPERATIONS = 1000

with PATH.open(newline="") as file:
    reader = csv.DictReader(file)
    columns = reader.fieldnames
    rows = list(reader)

assert len(rows) == EXPECTED_ROWS, "Incorrect row count"
assert len(columns) == EXPECTED_COLUMNS, "Incorrect column count"

expected_configs = set(itertools.product(
    FAULTS, CORES, WORKLOADS, SCHEDULERS
))

observed_configs = set()
campaign_ids = set()

summary = Counter()
fault_summary = {}
workload_summary = {}
scheduler_summary = {}
core_summary = {}

total_operations = 0
total_activations = 0
total_failed_operations = 0
total_violations = 0

latencies = []

checks = 0


def check(condition, message, campaign_id):
    global checks
    checks += 1

    if not condition:
        raise AssertionError(
            f"Campaign {campaign_id}: {message}"
        )


def update_summary(table, key, outcome):
    if key not in table:
        table[key] = Counter()

    table[key]["total"] += 1
    table[key][outcome] += 1


def optional_int(value):
    return int(value) if value != "" else None


for row in rows:

    cid = int(row["campaign_id"])

    check(cid not in campaign_ids,
          "Duplicate campaign ID", cid)

    campaign_ids.add(cid)

    fault = row["fault_type"]
    cores = int(row["core_count"])
    workload = row["workload"]
    scheduler = row["scheduler"]

    config = (fault, cores, workload, scheduler)

    check(config in expected_configs,
          "Unexpected configuration", cid)

    check(config not in observed_configs,
          "Duplicate configuration", cid)

    observed_configs.add(config)

    check(int(row["address_count"]) == 8,
          "Incorrect address count", cid)

    check(int(row["workload_seed"]) == 42,
          "Incorrect workload seed", cid)

    check(int(row["scheduling_seed"]) == 43,
          "Incorrect scheduling seed", cid)

    n = int(row["total_operations"])
    activations = int(row["fault_activations"])
    activating_ops = int(row["activating_operations"])
    failed_ops = int(row["failed_operations"])

    inv = int(row["invariant_violations"])
    data = int(row["data_violations"])
    trans = int(row["transition_violations"])

    violations = int(row["total_violations"])

    inv_ops = int(row["invariant_detection_operations"])
    data_ops = int(row["data_detection_operations"])
    trans_ops = int(row["transition_detection_operations"])

    first_activation = optional_int(
        row["first_activation_operation"]
    )

    first_detection = optional_int(
        row["first_detection_operation"]
    )

    latency = optional_int(row["detection_latency"])

    baseline_failed = int(row["baseline_failed_operations"])

    activated = int(row["activated"])
    detected = int(row["detected"])
    activated_detected = int(row["activated_and_detected"])
    baseline_passed = int(row["baseline_passed"])

    # Configuration and operation accounting.

    check(n == EXPECTED_OPERATIONS,
          "Incorrect operation count", cid)

    check(n == int(row["operation_count"]),
          "Requested and executed operations differ", cid)

    check(all(x >= 0 for x in [
        activations, activating_ops, failed_ops,
        inv, data, trans, violations,
        inv_ops, data_ops, trans_ops, baseline_failed
    ]), "Negative metric", cid)

    check(0 <= activating_ops <= n,
          "Invalid activating operation count", cid)

    check(activations >= activating_ops,
          "Activations fewer than activating operations", cid)

    check((activations > 0) == (activating_ops > 0),
          "Activation accounting mismatch", cid)

    check(0 <= failed_ops <= n,
          "Invalid failed operation count", cid)

    # Violation accounting.

    check(violations == inv + data + trans,
          "Total violation mismatch", cid)

    check(violations >= failed_ops,
          "Violations fewer than failed operations", cid)

    check((violations > 0) == (failed_ops > 0),
          "Failure and violation mismatch", cid)

    for count, detection_ops in [
        (inv, inv_ops),
        (data, data_ops),
        (trans, trans_ops),
    ]:
        check(0 <= detection_ops <= failed_ops,
              "Invalid checker detection count", cid)

        check(detection_ops <= count,
              "Detection operations exceed violations", cid)

        check((count > 0) == (detection_ops > 0),
              "Checker detection accounting mismatch", cid)

    check(inv_ops + data_ops + trans_ops >= failed_ops,
          "Checker detection union mismatch", cid)

    # Boolean metric consistency.

    check(activated == int(activations > 0),
          "Activation flag mismatch", cid)

    check(detected == int(failed_ops > 0),
          "Detection flag mismatch", cid)

    check(0 <= baseline_failed <= n,
          "Invalid baseline failure count", cid)

    check(baseline_passed == int(baseline_failed == 0),
          "Baseline flag mismatch", cid)

    # Operation indices.

    if activated:
        check(first_activation is not None,
              "Missing first activation", cid)

        check(1 <= first_activation <= n,
              "Invalid first activation index", cid)
    else:
        check(first_activation is None,
              "Unexpected activation index", cid)

    if detected:
        check(first_detection is not None,
              "Missing first detection", cid)

        check(1 <= first_detection <= n,
              "Invalid first detection index", cid)
    else:
        check(first_detection is None,
              "Unexpected detection index", cid)

    # Independently calculate valid attribution.

    expected_attribution = (
        activated
        and detected
        and baseline_passed
        and first_activation is not None
        and first_detection is not None
        and first_detection >= first_activation
    )

    check(
        activated_detected == int(expected_attribution),
        "Detection attribution mismatch", cid
    )

    if expected_attribution:

        expected_latency = (
            first_detection - first_activation
        )

        check(latency == expected_latency,
              "Incorrect detection latency", cid)

        latencies.append(latency)

    else:
        check(latency is None,
              "Unexpected detection latency", cid)

    # Independently classify campaign outcome.

    if not baseline_passed or (
        detected and not expected_attribution
    ):
        outcome = "invalid"

    elif not activated:
        outcome = "non_activated"

    elif expected_attribution:
        outcome = "detected"

    else:
        outcome = "undetected"

    summary[outcome] += 1

    update_summary(fault_summary, fault, outcome)
    update_summary(workload_summary, workload, outcome)
    update_summary(scheduler_summary, scheduler, outcome)
    update_summary(core_summary, cores, outcome)

    total_operations += n
    total_activations += activations
    total_failed_operations += failed_ops
    total_violations += violations


assert observed_configs == expected_configs
assert campaign_ids == set(range(1, EXPECTED_ROWS + 1))

assert total_operations == 432000
assert sum(summary.values()) == EXPECTED_ROWS

valid = EXPECTED_ROWS - summary["invalid"]

activated_runs = (
    summary["detected"] + summary["undetected"]
)

assert valid == activated_runs + summary["non_activated"]

assert summary["invalid"] == 0, "Invalid campaigns found"


def rate(numerator, denominator):
    if denominator == 0:
        return "N/A"

    return f"{100 * numerator / denominator:.2f}%"


def print_summary(title, table):

    print(f"\n===== {title} =====")

    print(
        f"{'Category':<30}"
        f"{'Total':>7}"
        f"{'Active':>8}"
        f"{'Detect':>8}"
        f"{'No act':>8}"
        f"{'AR':>10}"
        f"{'DR':>10}"
    )

    for key, counts in table.items():

        active = (
            counts["detected"] + counts["undetected"]
        )

        valid_count = (
            counts["total"] - counts["invalid"]
        )

        print(
            f"{str(key):<30}"
            f"{counts['total']:>7}"
            f"{active:>8}"
            f"{counts['detected']:>8}"
            f"{counts['non_activated']:>8}"
            f"{rate(active, valid_count):>10}"
            f"{rate(counts['detected'], active):>10}"
        )


print("===== DATASET VALIDATION =====")
print("All validation checks PASSED")
print(f"Row-level checks executed: {checks}")
print(f"Rows: {len(rows)}")
print(f"Columns: {len(columns)}")
print(f"Unique configurations: {len(observed_configs)}")

print("\n===== GLOBAL SUMMARY =====")
print(f"Valid campaigns: {valid}")
print(f"Invalid campaigns: {summary['invalid']}")
print(f"Activated campaigns: {activated_runs}")
print(f"Detected campaigns: {summary['detected']}")
print(f"Undetected campaigns: {summary['undetected']}")
print(f"Non-activated campaigns: {summary['non_activated']}")

print(
    "Activation rate:",
    rate(activated_runs, valid)
)

print(
    "Conditional detection rate:",
    rate(summary["detected"], activated_runs)
)

print(f"\nFault-enabled operations: {total_operations}")
print(f"Total fault activations: {total_activations}")
print(f"Total failed operations: {total_failed_operations}")
print(f"Total violations: {total_violations}")

print_summary("PER-FAULT SUMMARY", fault_summary)
print_summary("PER-WORKLOAD SUMMARY", workload_summary)
print_summary("PER-SCHEDULER SUMMARY", scheduler_summary)
print_summary("PER-CORE-COUNT SUMMARY", core_summary)

print("\n===== DETECTION LATENCY =====")

if latencies:
    print(f"Detected campaigns: {len(latencies)}")
    print(f"Minimum latency: {min(latencies)}")
    print(f"Maximum latency: {max(latencies)}")
    print(f"Mean latency: {sum(latencies) / len(latencies):.4f}")

    print("\nLatency distribution:")

    for latency, count in sorted(Counter(latencies).items()):
        print(f"{latency} operations: {count} campaigns")

else:
    print("No valid detected campaigns")

print("\n===== VALIDATION COMPLETE =====")
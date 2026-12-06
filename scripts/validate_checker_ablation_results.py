import csv
from pathlib import Path
from collections import defaultdict, Counter
from statistics import mean, median

ABLATION_PATH = Path(
    "results/metrics/checker_ablation_results.csv"
)

CAMPAIGN_PATH = Path(
    "results/metrics/fault_campaign_results.csv"
)

MASKS = {
    1: "I",
    2: "D",
    3: "I+D",
    4: "T",
    5: "I+T",
    6: "D+T",
    7: "I+D+T",
}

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

checks = 0


def check(condition, message, cid="-"):
    global checks
    checks += 1

    if not condition:
        raise AssertionError(
            f"Campaign {cid}: {message}"
        )


def opt_int(value):
    return int(value) if value != "" else None


def rate(numerator, denominator):
    if denominator == 0:
        return "N/A"

    return f"{100 * numerator / denominator:.2f}%"


# Load original campaign dataset.
with CAMPAIGN_PATH.open(newline="") as file:
    original_rows = list(csv.DictReader(file))

original = {
    int(row["campaign_id"]): row
    for row in original_rows
}

check(len(original_rows) == 432,
      "Incorrect original campaign count")

check(len(original) == 432,
      "Duplicate original campaign IDs")


# Load ablation dataset.
with ABLATION_PATH.open(newline="") as file:
    reader = csv.DictReader(file)
    columns = reader.fieldnames
    rows = list(reader)

check(len(rows) == 3024,
      "Incorrect ablation row count")

check(len(columns) == 21,
      "Incorrect ablation column count")

campaigns = defaultdict(dict)

for row in rows:

    cid = int(row["campaign_id"])
    mask = int(row["checker_mask"])

    check(cid in original,
          "Unknown campaign ID", cid)

    check(mask in MASKS,
          "Invalid checker mask", cid)

    check(row["checker_configuration"] == MASKS[mask],
          "Checker configuration mismatch", cid)

    check(mask not in campaigns[cid],
          "Duplicate checker configuration", cid)

    campaigns[cid][mask] = row


check(len(campaigns) == 432,
      "Incorrect number of unique campaigns")

check(set(campaigns) == set(original),
      "Campaign ID coverage mismatch")


# Fields that must reproduce the original pilot exactly.
shared_fields = [
    "fault_type",
    "core_count",
    "address_count",
    "operation_count",
    "workload",
    "scheduler",
    "workload_seed",
    "scheduling_seed",
    "total_operations",
    "fault_activations",
    "activated",
    "baseline_passed",
    "first_activation_operation",
]

summary = defaultdict(Counter)
fault_summary = defaultdict(lambda: defaultdict(Counter))

latencies = defaultdict(list)

marginal = {
    1: Counter(),
    2: Counter(),
    4: Counter(),
}

# Additional checker contribution distributions.
for cid, configurations in campaigns.items():

    check(set(configurations) == set(MASKS),
          "Missing checker configuration", cid)

    reference = original[cid]

    for mask, row in configurations.items():

        # Verify identical campaign conditions.
        for field in shared_fields:

            check(
                row[field] == reference[field],
                f"Original campaign mismatch: {field}",
                cid
            )

        n = int(row["total_operations"])
        activations = int(row["fault_activations"])

        activated = int(row["activated"])
        baseline_passed = int(row["baseline_passed"])

        failed = int(row["failed_operations"])
        detected = int(row["detected"])

        valid_detection = int(row["valid_detection"])

        first_activation = opt_int(
            row["first_activation_operation"]
        )

        first_detection = opt_int(
            row["first_detection_operation"]
        )

        latency = opt_int(
            row["detection_latency"]
        )

        # Basic accounting.
        check(n == 1000,
              "Unexpected operation count", cid)

        check(0 <= failed <= n,
              "Invalid failed-operation count", cid)

        check(activations >= 0,
              "Negative activations", cid)

        check(activated == int(activations > 0),
              "Activation flag mismatch", cid)

        check(detected == int(failed > 0),
              "Detection flag mismatch", cid)

        check(baseline_passed == 1,
              "Fault-free baseline failed", cid)

        if activated:
            check(first_activation is not None,
                  "Missing activation index", cid)

            check(1 <= first_activation <= n,
                  "Invalid activation index", cid)

        else:
            check(first_activation is None,
                  "Unexpected activation index", cid)

        if detected:

            check(first_detection is not None,
                  "Missing first detection", cid)

            check(1 <= first_detection <= n,
                  "Invalid first-detection index", cid)

            check(activated == 1,
                  "Detection without activation", cid)

            check(first_detection >= first_activation,
                  "Detection precedes activation", cid)

        else:

            check(first_detection is None,
                  "Unexpected first detection", cid)

        expected_valid = (
            baseline_passed == 1
            and activated == 1
            and detected == 1
            and first_detection is not None
            and first_activation is not None
            and first_detection >= first_activation
        )

        check(valid_detection == int(expected_valid),
              "Detection attribution mismatch", cid)

        if expected_valid:

            check(
                latency ==
                first_detection - first_activation,
                "Detection latency mismatch", cid
            )

            latencies[mask].append(latency)

        else:

            check(latency is None,
                  "Unexpected detection latency", cid)

        # Aggregate results.
        for counts in [
            summary[mask],
            fault_summary[row["fault_type"]][mask]
        ]:

            counts["total"] += 1
            counts["activated"] += activated
            counts["detected"] += valid_detection
            counts["failed_operations"] += failed

            if activated and not valid_detection:
                counts["undetected"] += 1

    # Validate all-checker equivalence to original pilot.
    all_checkers = configurations[7]

    for field in [
        "failed_operations",
        "detected",
        "first_detection_operation",
        "detection_latency",
    ]:
        check(
            all_checkers[field] == reference[field],
            f"All-checker mismatch: {field}", cid
        )

    check(
        all_checkers["valid_detection"] ==
        reference["activated_and_detected"],
        "All-checker attribution mismatch", cid
    )

    # Validate individual checker accounting.
    individual_fields = {
        1: "invariant_detection_operations",
        2: "data_detection_operations",
        4: "transition_detection_operations",
    }

    for mask, field in individual_fields.items():

        check(
            configurations[mask]["failed_operations"] ==
            reference[field],
            "Individual checker accounting mismatch",
            cid
        )

    # Validate pairwise union bounds.
    for a, b, union in [
        (1, 2, 3),
        (1, 4, 5),
        (2, 4, 6),
    ]:

        fa = int(configurations[a]["failed_operations"])
        fb = int(configurations[b]["failed_operations"])
        fu = int(configurations[union]["failed_operations"])

        check(max(fa, fb) <= fu <= fa + fb,
              "Invalid checker union count", cid)

    # Validate subset monotonicity.
    for a in MASKS:
        for b in MASKS:

            if (a & b) != a:
                continue

            ra = configurations[a]
            rb = configurations[b]

            fa = int(ra["failed_operations"])
            fb = int(rb["failed_operations"])

            check(fa <= fb,
                  "Failed-operation monotonicity violation",
                  cid)

            ta = opt_int(
                ra["first_detection_operation"]
            )

            tb = opt_int(
                rb["first_detection_operation"]
            )

            if ta is not None:

                check(tb is not None,
                      "Superset missed detected campaign",
                      cid)

                check(tb <= ta,
                      "Detection timing monotonicity violation",
                      cid)

    # Marginal contribution of each checker.
    full_failed = int(
        all_checkers["failed_operations"]
    )

    full_detected = int(
        all_checkers["valid_detection"]
    )

    full_latency = opt_int(
        all_checkers["detection_latency"]
    )

    for removed in [1, 2, 4]:

        remaining = 7 ^ removed
        reduced = configurations[remaining]

        reduced_failed = int(
            reduced["failed_operations"]
        )

        reduced_detected = int(
            reduced["valid_detection"]
        )

        lost_ops = full_failed - reduced_failed

        marginal[removed]["lost_operations"] += lost_ops

        if lost_ops > 0:
            marginal[removed]["affected_campaigns"] += 1

        if full_detected and not reduced_detected:
            marginal[removed]["lost_campaigns"] += 1

        if full_detected and reduced_detected:

            reduced_latency = opt_int(
                reduced["detection_latency"]
            )

            added_latency = reduced_latency - full_latency

            if added_latency > 0:

                marginal[removed]["delayed_campaigns"] += 1

                marginal[removed]["added_latency"] += (
                    added_latency
                )

                marginal[removed]["max_added_latency"] = max(
                    marginal[removed]["max_added_latency"],
                    added_latency
                )


# Print validation results.
print("===== ABLATION DATASET VALIDATION =====")
print("All validation checks PASSED")
print(f"Checks executed: {checks}")
print(f"Rows: {len(rows)}")
print(f"Columns: {len(columns)}")
print(f"Unique campaigns: {len(campaigns)}")
print("Original pilot equivalence: PASS")
print("Individual checker equivalence: PASS")
print("Pairwise union bounds: PASS")
print("Checker subset monotonicity: PASS")


# Global checker effectiveness.
print("\n===== CHECKER EFFECTIVENESS =====")

print(
    f"{'Checker':<12}"
    f"{'Active':>9}"
    f"{'Detected':>10}"
    f"{'Missed':>9}"
    f"{'DR':>11}"
    f"{'Failed ops':>14}"
)

for mask, name in MASKS.items():

    counts = summary[mask]

    print(
        f"{name:<12}"
        f"{counts['activated']:>9}"
        f"{counts['detected']:>10}"
        f"{counts['undetected']:>9}"
        f"{rate(counts['detected'], counts['activated']):>11}"
        f"{counts['failed_operations']:>14}"
    )


# Per-fault detected campaign counts.
print("\n===== PER-FAULT DETECTION MATRIX =====")
print("Each cell: detected / activated")

print(
    f"{'Fault':<30}" +
    "".join(f"{name:>11}" for name in MASKS.values())
)

for fault in FAULTS:

    cells = []

    for mask in MASKS:

        counts = fault_summary[fault][mask]

        cells.append(
            f"{counts['detected']}/{counts['activated']}"
        )

    print(
        f"{fault:<30}" +
        "".join(f"{cell:>11}" for cell in cells)
    )


# Detection latency distributions.
print("\n===== DETECTION LATENCY =====")

print(
    f"{'Checker':<12}"
    f"{'Detected':>10}"
    f"{'Min':>8}"
    f"{'Median':>10}"
    f"{'Mean':>12}"
    f"{'Max':>8}"
)

for mask, name in MASKS.items():

    values = latencies[mask]

    if not values:
        print(f"{name:<12} No detections")
        continue

    print(
        f"{name:<12}"
        f"{len(values):>10}"
        f"{min(values):>8}"
        f"{median(values):>10.2f}"
        f"{mean(values):>12.4f}"
        f"{max(values):>8}"
    )


# Marginal contribution.
print("\n===== CHECKER REMOVAL ANALYSIS =====")

full_failed_ops = summary[7]["failed_operations"]

for removed in [1, 2, 4]:

    counts = marginal[removed]

    print(f"\nRemove: {MASKS[removed]}")
    print(f"Remaining: {MASKS[7 ^ removed]}")

    print(
        "Lost detected campaigns:",
        counts["lost_campaigns"]
    )

    print(
        "Campaigns with fewer flagged operations:",
        counts["affected_campaigns"]
    )

    print(
        "Lost flagged operations:",
        counts["lost_operations"]
    )

    print(
        "Flagged-operation reduction:",
        rate(counts["lost_operations"], full_failed_ops)
    )

    print(
        "Detected campaigns with increased latency:",
        counts["delayed_campaigns"]
    )

    print(
        "Maximum added latency:",
        counts["max_added_latency"]
    )

    if counts["delayed_campaigns"] > 0:

        print(
            "Mean added latency among delayed campaigns:",
            counts["added_latency"] /
            counts["delayed_campaigns"]
        )

print("\n===== VALIDATION COMPLETE =====")
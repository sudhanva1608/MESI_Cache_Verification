import csv
from pathlib import Path
from itertools import product

INPUT_PATH = Path(
    "results/metrics/verification_scope_comparison.csv"
)

with INPUT_PATH.open(newline="") as file:
    rows = list(csv.DictReader(file))

assert len(rows) == 432, "Incorrect campaign count"

faults = [
    "SkipInvalidation",
    "SkipDowngrade",
    "StaleReadData",
    "SkipWriteback",
    "IncorrectRequesterState",
    "IncorrectBusAction",
    "MissingInvalidationMetadata",
    "CorruptWriteData"
]

cores = [2, 4, 8]

workloads = [
    "Random",
    "ReadIntensive",
    "WriteIntensive",
    "Hotspot",
    "PrivateAddress",
    "PingPong"
]

schedulers = [
    "Sequential",
    "RoundRobin",
    "Random"
]

expected = set(
    product(faults, cores, workloads, schedulers)
)

actual = {
    (
        row["fault_type"],
        int(row["core_count"]),
        row["workload"],
        row["scheduler"]
    )
    for row in rows
}

assert actual == expected, "Configuration coverage mismatch"

assert len(actual) == len(rows), "Duplicate configurations"

ids = {int(row["campaign_id"]) for row in rows}

assert ids == set(range(1, 433)), "Invalid campaign IDs"

print("PASS: Campaign count")
print("PASS: Complete configuration coverage")
print("PASS: No duplicate configurations")
print("PASS: Campaign IDs")
for row in rows:

    campaign = row["campaign_id"]

    assert int(row["operation_count"]) == 1000
    assert int(row["address_count"]) == 8
    assert int(row["workload_seed"]) == 42
    assert int(row["scheduling_seed"]) == 43

    assert (
        row["local_fault_activations"] ==
        row["global_fault_activations"]
    ), f"Activation mismatch: {campaign}"

    assert (
        row["local_activating_operations"] ==
        row["global_activating_operations"]
    ), f"Activating operations mismatch: {campaign}"

    assert (
        row["local_first_activation"] ==
        row["global_first_activation"]
    ), f"First activation mismatch: {campaign}"

    for scope in ["local", "global"]:

        activations = int(
            row[f"{scope}_fault_activations"]
        )

        activating_ops = int(
            row[f"{scope}_activating_operations"]
        )

        failed = int(
            row[f"{scope}_failed_operations"]
        )

        violations = int(
            row[f"{scope}_total_violations"]
        )

        baseline = int(
            row[f"{scope}_baseline_failed_operations"]
        )

        detected = int(row[f"{scope}_detected"])

        first_activation = row[f"{scope}_first_activation"]
        first_detection = row[f"{scope}_first_detection"]
        latency = row[f"{scope}_detection_latency"]

        assert activations >= activating_ops >= 0
        assert 0 <= activating_ops <= 1000
        assert 0 <= failed <= 1000
        assert violations >= failed
        assert baseline == 0

        assert detected in [0, 1]
        assert detected == int(failed > 0)
        assert (activations > 0) == (activating_ops > 0)

        if activations == 0:

            assert detected == 0
            assert first_activation == ""

        else:

            assert 1 <= int(first_activation) <= 1000

        if detected:

            assert activations > 0

            activation = int(first_activation)
            detection = int(first_detection)

            assert activation <= detection <= 1000
            assert int(latency) == detection - activation

        else:

            assert first_detection == ""
            assert latency == ""

print("PASS: Experimental parameters")
print("PASS: Paired fault activation consistency")
print("PASS: Metric accounting")
print("PASS: Fault-free controls")
print("PASS: Detection attribution")
print("PASS: Detection latency")

print("\nAll 432 paired campaigns validated successfully")

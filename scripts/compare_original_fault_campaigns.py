import csv

with open("results/metrics/fault_campaign_integrated_results.csv") as file:
    original = list(csv.DictReader(file))

with open("results/metrics/verification_scope_comparison.csv") as file:
    comparison = list(csv.DictReader(file))


def key(row):
    return (
        row["fault_type"],
        row["core_count"],
        row["address_count"],
        row["operation_count"],
        row["workload"],
        row["scheduler"],
        row["workload_seed"],
        row["scheduling_seed"]
    )


original_map = {
    key(row): row for row in original
}

comparison_map = {
    key(row): row for row in comparison
}

assert len(original) == len(original_map) == 432
assert len(comparison) == len(comparison_map) == 432

assert original_map.keys() == comparison_map.keys(), \
    "Configuration mismatch"

metrics = {
    "fault_activations": "global_fault_activations",
    "activating_operations": "global_activating_operations",
    "failed_operations": "global_failed_operations",
    "total_violations": "global_total_violations",
    "first_activation_operation": "global_first_activation",
    "first_detection_operation": "global_first_detection",
    "detection_latency": "global_detection_latency",
    "baseline_failed_operations": "global_baseline_failed_operations"
}

checks = 0

for row in comparison:

    old = original_map[key(row)]

    for original_field, new_field in metrics.items():

        assert old[original_field] == row[new_field], (
            f"Mismatch in campaign {row['campaign_id']}: "
            f"{original_field}"
        )

        checks += 1

print("PASS: All 432 configurations matched")
print(f"PASS: All {checks} metric comparisons matched")
print("PASS: Original global verification behaviour preserved")

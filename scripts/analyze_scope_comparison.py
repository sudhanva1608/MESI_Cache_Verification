import csv
from statistics import mean

with open(
    "results/metrics/verification_scope_comparison.csv"
) as file:
    rows = list(csv.DictReader(file))

activated = [
    r for r in rows
    if int(r["local_fault_activations"]) > 0
]

local_detected = [
    r for r in activated
    if r["local_detected"] == "1"
]

global_detected = [
    r for r in activated
    if r["global_detected"] == "1"
]

both_detected = [
    r for r in activated
    if r["local_detected"] == "1"
    and r["global_detected"] == "1"
]

local_only = [
    r for r in activated
    if r["local_detected"] == "1"
    and r["global_detected"] == "0"
]

global_only = [
    r for r in activated
    if r["local_detected"] == "0"
    and r["global_detected"] == "1"
]

neither_detected = [
    r for r in activated
    if r["local_detected"] == "0"
    and r["global_detected"] == "0"
]

print("=== DETECTION EFFECTIVENESS ===")

print("Total campaigns:", len(rows))
print("Activated campaigns:", len(activated))
print("Non-activated campaigns:", len(rows) - len(activated))

print("Local detections:", len(local_detected))
print("Global detections:", len(global_detected))

if activated:
    print(
        "Local detection rate:",
        f"{len(local_detected)/len(activated)*100:.2f}%"
    )

    print(
        "Global detection rate:",
        f"{len(global_detected)/len(activated)*100:.2f}%"
    )

print("\n=== PAIRED COMPARISON ===")

print("Both detected:", len(both_detected))
print("Local only:", len(local_only))
print("Global only:", len(global_only))
print("Neither detected:", len(neither_detected))

print("\n=== DETECTION LATENCY ===")

if both_detected:

    local_latency = [
        int(r["local_detection_latency"])
        for r in both_detected
    ]

    global_latency = [
        int(r["global_detection_latency"])
        for r in both_detected
    ]

    print("Local mean latency:", mean(local_latency))
    print("Global mean latency:", mean(global_latency))

    print("Local maximum latency:", max(local_latency))
    print("Global maximum latency:", max(global_latency))

    print(
        "Equal latency:",
        sum(a == b for a, b in zip(
            local_latency, global_latency
        ))
    )

    print(
        "Local earlier:",
        sum(a < b for a, b in zip(
            local_latency, global_latency
        ))
    )

    print(
        "Global earlier:",
        sum(a > b for a, b in zip(
            local_latency, global_latency
        ))
    )

print("\n=== VIOLATION ACCOUNTING ===")

print(
    "Local total violations:",
    sum(int(r["local_total_violations"]) for r in rows)
)

print(
    "Global total violations:",
    sum(int(r["global_total_violations"]) for r in rows)
)

print(
    "Local failed operations:",
    sum(int(r["local_failed_operations"]) for r in rows)
)

print(
    "Global failed operations:",
    sum(int(r["global_failed_operations"]) for r in rows)
)

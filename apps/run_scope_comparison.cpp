#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <string>
#include <optional>
#include <stdexcept>

#include "../src/experiments/fault_campaign_runner.h"

std::string faultName(FaultType fault) {

    switch (fault) {

        case FaultType::None:
            return "None";

        case FaultType::SkipInvalidation:
            return "SkipInvalidation";

        case FaultType::SkipDowngrade:
            return "SkipDowngrade";

        case FaultType::StaleReadData:
            return "StaleReadData";

        case FaultType::SkipWriteback:
            return "SkipWriteback";

        case FaultType::IncorrectRequesterState:
            return "IncorrectRequesterState";

        case FaultType::IncorrectBusAction:
            return "IncorrectBusAction";

        case FaultType::MissingInvalidationMetadata:
            return "MissingInvalidationMetadata";

        case FaultType::CorruptWriteData:
            return "CorruptWriteData";
    }

    throw std::invalid_argument("Unknown fault type");
}

std::string optionalValue(
    const std::optional<std::size_t>& value
) {
    return value.has_value()
        ? std::to_string(value.value())
        : "";
}
std::string workloadName(WorkloadPattern pattern) {

    switch (pattern) {

        case WorkloadPattern::Random:
            return "Random";

        case WorkloadPattern::ReadIntensive:
            return "ReadIntensive";

        case WorkloadPattern::WriteIntensive:
            return "WriteIntensive";

        case WorkloadPattern::Hotspot:
            return "Hotspot";

        case WorkloadPattern::PrivateAddress:
            return "PrivateAddress";

        case WorkloadPattern::PingPong:
            return "PingPong";
    }

    throw std::invalid_argument("Unknown workload");
}

std::string schedulerName(SchedulingPolicy policy) {

    switch (policy) {

        case SchedulingPolicy::Sequential:
            return "Sequential";

        case SchedulingPolicy::RoundRobin:
            return "RoundRobin";

        case SchedulingPolicy::Random:
            return "Random";
    }

    throw std::invalid_argument("Unknown scheduler");
}
int main() {

    const std::vector<FaultType> faults = {
        FaultType::SkipInvalidation,
        FaultType::SkipDowngrade,
        FaultType::StaleReadData,
        FaultType::SkipWriteback,
        FaultType::IncorrectRequesterState,
        FaultType::IncorrectBusAction,
        FaultType::MissingInvalidationMetadata,
        FaultType::CorruptWriteData
    };

    const std::vector<std::size_t> coreCounts = {
        2, 4, 8
    };

    const std::vector<WorkloadPattern> workloads = {
        WorkloadPattern::Random,
        WorkloadPattern::ReadIntensive,
        WorkloadPattern::WriteIntensive,
        WorkloadPattern::Hotspot,
        WorkloadPattern::PrivateAddress,
        WorkloadPattern::PingPong
    };

    const std::vector<SchedulingPolicy> schedulers = {
        SchedulingPolicy::Sequential,
        SchedulingPolicy::RoundRobin,
        SchedulingPolicy::Random
    };

    const std::vector<int> addresses = {
        0, 1, 2, 3, 4, 5, 6, 7
    };

    const std::size_t operationCount = 1000;

    const std::size_t totalCampaigns =
        faults.size() *
        coreCounts.size() *
        workloads.size() *
        schedulers.size();

    std::size_t campaignId = 0;
    const std::string outputPath =
        "results/metrics/verification_scope_comparison.csv";

    std::filesystem::create_directories(
        "results/metrics"
    );

    std::ofstream csv(outputPath);

    if (!csv.is_open()) {
        std::cerr << "Failed to open CSV file\n";
        return 1;
    }

    csv << "campaign_id,"
        << "fault_type,"
        << "core_count,"
        << "address_count,"
        << "operation_count,"
        << "workload,"
        << "scheduler,"
        << "workload_seed,"
        << "scheduling_seed,"
        << "local_fault_activations,"
        << "global_fault_activations,"
        << "local_activating_operations,"
        << "global_activating_operations,"
        << "local_failed_operations,"
        << "global_failed_operations,"
        << "local_total_violations,"
        << "global_total_violations,"
        << "local_first_activation,"
        << "global_first_activation,"
        << "local_first_detection,"
        << "global_first_detection,"
        << "local_detection_latency,"
        << "global_detection_latency,"
        << "local_baseline_failed_operations,"
        << "global_baseline_failed_operations,"
        << "local_detected,"
        << "global_detected\n";
    for (auto fault : faults) {
        for (auto cores : coreCounts) {
            for (auto workload : workloads) {
                for (auto scheduler : schedulers) {

                    FaultCampaignConfiguration config;

                    config.fault.type = fault;

                    config.experiment.coreCount = cores;
                    config.experiment.addresses = addresses;
                    config.experiment.operationCount =
                        operationCount;

                    config.experiment.workload = workload;

                    config.experiment.schedulingPolicy =
                        scheduler;

                    config.experiment.workloadSeed = 42;
                    config.experiment.schedulingSeed = 43;

                    // Execute local verification.
                    config.scope =
                        VerificationScope::AccessedAddress;

                    auto localResult =
                        FaultCampaignRunner::run(config);

                    // Execute global verification.
                    config.scope =
                        VerificationScope::AllTrackedAddresses;

                    auto globalResult =
                        FaultCampaignRunner::run(config);

                    const auto& local = localResult.metrics;
                    const auto& global = globalResult.metrics;

                    ++campaignId;
                    // Validate operation counts.
                    if (local.totalOperations != operationCount ||
                        global.totalOperations != operationCount) {

                        throw std::runtime_error(
                            "Operation count mismatch"
                        );
                    }

                    // Validate fault-free controls.
                    if (!local.baselinePassed() ||
                        !global.baselinePassed()) {

                        throw std::runtime_error(
                            "Fault-free control failed"
                        );
                    }

                    // Validate identical fault activation metrics.
                    if (local.faultActivations !=
                            global.faultActivations ||

                        local.activatingOperations !=
                            global.activatingOperations ||

                        local.firstActivationOperation !=
                            global.firstActivationOperation) {

                        throw std::runtime_error(
                            "Fault activation mismatch"
                        );
                    }

                    // Validate detection attribution.
                    if ((local.wasDetected() &&
                         !local.activatedAndDetected()) ||

                        (global.wasDetected() &&
                         !global.activatedAndDetected())) {

                        throw std::runtime_error(
                            "Invalid fault detection attribution"
                        );
                    }
                    csv << campaignId << ","
                        << faultName(fault) << ","
                        << cores << ","
                        << addresses.size() << ","
                        << operationCount << ","
                        << workloadName(workload) << ","
                        << schedulerName(scheduler) << ","
                        << config.experiment.workloadSeed << ","
                        << config.experiment.schedulingSeed << ","
                        << local.faultActivations << ","
                        << global.faultActivations << ","
                        << local.activatingOperations << ","
                        << global.activatingOperations << ","
                        << local.failedOperations << ","
                        << global.failedOperations << ","
                        << local.totalViolations() << ","
                        << global.totalViolations() << ","
                        << optionalValue(local.firstActivationOperation) << ","
                        << optionalValue(global.firstActivationOperation) << ","
                        << optionalValue(local.firstDetectionOperation) << ","
                        << optionalValue(global.firstDetectionOperation) << ","
                        << optionalValue(local.detectionLatency()) << ","
                        << optionalValue(global.detectionLatency()) << ","
                        << local.baselineFailedOperations << ","
                        << global.baselineFailedOperations << ","
                        << local.wasDetected() << ","
                        << global.wasDetected() << "\n";

                    std::cout << "Completed campaign "
                              << campaignId << "/"
                              << totalCampaigns << "\n";
                }
            }
        }
    }
    if (campaignId != totalCampaigns) {

        std::cerr << "Campaign count mismatch\n";
        return 1;
    }

    csv.close();

    if (!csv) {
        std::cerr << "CSV writing failed\n";
        return 1;
    }

    std::cout << "\nScope comparison completed successfully\n";
    std::cout << "Total paired campaigns: "
              << campaignId << "\n";

    std::cout << "Results saved to: "
              << outputPath << "\n";

    return 0;
}

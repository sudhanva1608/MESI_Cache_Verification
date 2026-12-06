#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <string>
#include <stdexcept>
#include <optional>

#include "../src/experiments/fault_campaign_runner.h"

namespace {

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
std::string checkerName(CheckerMask mask) {
    switch (mask) {
        case 1: return "I";
        case 2: return "D";
        case 3: return "I+D";
        case 4: return "T";
        case 5: return "I+T";
        case 6: return "D+T";
        case 7: return "I+D+T";
    }

    throw std::invalid_argument(
        "Invalid checker mask"
    );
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

    throw std::invalid_argument("Unknown workload pattern");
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

    throw std::invalid_argument("Unknown scheduling policy");
}

std::string optionalValue(
    const std::optional<std::size_t>& value
) {
    if (!value.has_value()) {
        return "";
    }

    return std::to_string(value.value());
}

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

    std::filesystem::create_directories(
        "results/metrics"
    );

    std::ofstream csv(
        "results/metrics/checker_ablation_results.csv"
    );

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
        << "checker_mask,"
        << "checker_configuration,"
        << "total_operations,"
        << "fault_activations,"
        << "activated,"
        << "baseline_passed,"
        << "failed_operations,"
        << "detected,"
        << "first_activation_operation,"
        << "first_detection_operation,"
        << "detection_latency,"
        << "valid_detection\n";

    std::size_t campaignId = 0;

    std::size_t activatedRuns = 0;
    std::size_t detectedRuns = 0;
    std::size_t undetectedActivatedRuns = 0;
    std::size_t nonActivatedRuns = 0;
    std::size_t invalidRuns = 0;

    std::size_t totalFaultyOperations = 0;
    std::size_t totalBaselineOperations = 0;

    const std::size_t totalCampaigns =
        faults.size() *
        coreCounts.size() *
        workloads.size() *
        schedulers.size();

    for (auto fault : faults) {
        for (auto cores : coreCounts) {
            for (auto workload : workloads) {
                for (auto scheduler : schedulers) {

                    FaultCampaignConfiguration config;

                    config.fault.type = fault;

                    config.experiment.coreCount = cores;
                    config.experiment.addresses = {0,1,2,3,4,5,6,7};

                    config.experiment.operationCount = 1000;

                    config.experiment.workload = workload;

                    config.experiment.schedulingPolicy =
                        scheduler;

                    config.experiment.workloadSeed = 42;

                    config.experiment.schedulingSeed = 43;

                    auto result =
                        FaultCampaignRunner::run(config);

                    const auto& m = result.metrics;

                    ++campaignId;

                    totalFaultyOperations +=
                        m.totalOperations;

                    totalBaselineOperations +=
                        m.totalOperations;

                    // Reject unreliable detection attribution.
                    bool invalid =
                        !m.baselinePassed() ||
                        (
                            m.wasDetected() &&
                            !m.activatedAndDetected()
                        );

                    if (invalid) {
                        ++invalidRuns;

                    } else if (!m.wasActivated()) {
                        ++nonActivatedRuns;

                    } else {
                        ++activatedRuns;

                        if (m.activatedAndDetected()) {
                            ++detectedRuns;
                        } else {
                            ++undetectedActivatedRuns;
                        }
                    }

                    for (CheckerMask mask = 1;
                         mask <= CheckerMasks::All;
                         ++mask) {

                        const auto& checker =
                            m.ablationMetrics[mask];

                        auto latency =
                            checker.detectionLatency(
                                m.firstActivationOperation
                            );

                        bool validDetection =
                            m.baselinePassed() &&
                            m.wasActivated() &&
                            checker.wasDetected() &&
                            latency.has_value();

                        csv << campaignId << ','
                            << faultName(fault) << ','
                            << cores << ','
                            << config.experiment.addresses.size() << ','
                            << config.experiment.operationCount << ','
                            << workloadName(workload) << ','
                            << schedulerName(scheduler) << ','
                            << config.experiment.workloadSeed << ','
                            << config.experiment.schedulingSeed << ','
                            << static_cast<int>(mask) << ','
                            << checkerName(mask) << ','
                            << m.totalOperations << ','
                            << m.faultActivations << ','
                            << m.wasActivated() << ','
                            << m.baselinePassed() << ','
                            << checker.failedOperations << ','
                            << checker.wasDetected() << ','
                            << optionalValue(
                                m.firstActivationOperation
                            ) << ','
                            << optionalValue(
                                checker.firstDetectionOperation
                            ) << ','
                            << optionalValue(
                                validDetection
                                    ? latency
                                    : std::nullopt
                            ) << ','
                            << validDetection << '\n';
                    }

                    std::cout
                        << "[" << campaignId
                        << "/" << totalCampaigns << "] "
                        << faultName(fault)
                        << " | Cores: " << cores
                        << " | " << workloadName(workload)
                        << " | " << schedulerName(scheduler)
                        << " | Activations: "
                        << m.faultActivations
                        << " | Failed ops: "
                        << m.failedOperations
                        << '\n';
                }
            }
        }
    }

    csv.close();

    const std::size_t validRuns =
        campaignId - invalidRuns;

    std::cout << "\n===== FAULT CAMPAIGN SUMMARY =====\n";

    std::cout << "Total campaigns: "
              << campaignId << '\n';

    std::cout << "Valid campaigns: "
              << validRuns << '\n';

    std::cout << "Invalid campaigns: "
              << invalidRuns << '\n';

    std::cout << "Activated campaigns: "
              << activatedRuns << '\n';

    std::cout << "Detected campaigns: "
              << detectedRuns << '\n';

    std::cout << "Undetected activated campaigns: "
              << undetectedActivatedRuns << '\n';

    std::cout << "Non-activated campaigns: "
              << nonActivatedRuns << '\n';

    std::cout << "Fault-enabled operations: "
              << totalFaultyOperations << '\n';

    std::cout << "Fault-free control operations: "
              << totalBaselineOperations << '\n';

    std::cout << "Total verified operations: "
              << totalFaultyOperations +
                 totalBaselineOperations
              << '\n';

    if (validRuns > 0) {
        double activationRate =
            100.0 * activatedRuns / validRuns;

        std::cout << "Activation rate: "
                  << activationRate << "%\n";
    } else {
        std::cout << "Activation rate: N/A\n";
    }

    if (activatedRuns > 0) {
        double detectionRate =
            100.0 * detectedRuns / activatedRuns;

        std::cout << "Conditional detection rate: "
                  << detectionRate << "%\n";
    } else {
        std::cout
            << "Conditional detection rate: N/A\n";
    }

    std::cout << "\nAblation observations: "
              << campaignId * 7 << '\n';

    std::cout
        << "CSV: results/metrics/"
        << "checker_ablation_results.csv\n";

    return invalidRuns == 0 ? 0 : 1;
}
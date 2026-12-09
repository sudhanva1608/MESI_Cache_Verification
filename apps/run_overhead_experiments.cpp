#include "../src/experiments/verification_overhead_runner.h"
#include <cstdint>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <string>
#include <iomanip>
#include <stdexcept>

std::vector<int> generateAddresses(
    std::size_t addressCount
) {

    std::vector<int> addresses;

    for (std::size_t i = 0; i < addressCount; ++i) {

        addresses.push_back(
            static_cast<int>((i + 1) * 100)
        );
    }

    return addresses;
}
std::string workloadToString(WorkloadPattern workload) {

    switch (workload) {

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

std::string policyToString(SchedulingPolicy policy) {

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
int main() {

    const std::vector<std::size_t> coreCounts = {
        2,4,8
    };

    const std::vector<std::size_t> addressCounts = {
         8,16,32
    };

    const std::vector<WorkloadPattern> workloads = {
        WorkloadPattern::Random,
        WorkloadPattern::ReadIntensive,
        WorkloadPattern::WriteIntensive,
        WorkloadPattern::Hotspot,
        WorkloadPattern::PrivateAddress,
        WorkloadPattern::PingPong
    };

    const std::vector<SchedulingPolicy> policies = {
        SchedulingPolicy::Sequential,
        SchedulingPolicy::RoundRobin,
        SchedulingPolicy::Random
    };

    const std::size_t repetitions = 6;
    const std::size_t operationCount = 10000;

    const std::uint32_t workloadSeed = 42;
    const std::uint32_t schedulingSeed = 43;
    const std::filesystem::path outputPath =
	"results/metrics/verification_overhead_results.csv";
    std::filesystem::create_directories(
        outputPath.parent_path()
    );

    std::ofstream output(outputPath);

    if (!output.is_open()) {

        std::cerr << "Failed to open output file\n";

        return 1;
    }

    output << std::setprecision(17);

    output << "experiment_id,"
           << "core_count,"
           << "address_count,"
           << "workload,"
           << "scheduling_policy,"
           << "workload_seed,"
           << "scheduling_seed,"
           << "repetition,"
           << "operation_count,"
           << "baseline_time_ms,"
           << "local_time_ms,"
           << "global_time_ms,"
           << "baseline_throughput,"
           << "local_throughput,"
           << "global_throughput,"
           << "local_overhead_percent,"
           << "global_overhead_percent,"
           << "local_slowdown,"
           << "global_slowdown,"
           << "local_violations,"
           << "global_violations\n";

    std::size_t experimentCounter = 1;
    for (auto coreCount : coreCounts) {

        for (auto addressCount : addressCounts) {

            for (auto workload : workloads) {

                for (auto policy : policies) {

                    ExperimentConfiguration config;

                    config.coreCount = coreCount;
                    config.operationCount = operationCount;
                    config.addresses =
                        generateAddresses(addressCount);

                    config.workload = workload;
                    config.schedulingPolicy = policy;
                    config.workloadSeed = workloadSeed;
                    config.schedulingSeed = schedulingSeed;
		    // Untimed warm-up before measured repetitions.
		    VerificationOverheadRunner::run(config, 0);
                    for (std::size_t rep = 0;
                         rep < repetitions; ++rep) {

                        config.experimentId =
                            "OEXP" +
                            std::to_string(experimentCounter);

                        auto result =
                            VerificationOverheadRunner::run(
                                config, rep
                            );

                        const auto& baseline =
                            result.baseline;

                        const auto& local =
                            result.accessedAddress;

                        const auto& global =
                            result.allTrackedAddresses;

                        if (baseline.executionTimeMs <= 0.0 ||
                            local.executionTimeMs <= 0.0 ||
                            global.executionTimeMs <= 0.0) {

                            throw std::runtime_error(
                                "Invalid execution time"
                            );
                        }

                        if (baseline.totalOperations != operationCount ||
                            local.totalOperations != operationCount ||
                            global.totalOperations != operationCount) {

                            throw std::runtime_error(
                                "Operation count mismatch"
                            );
                        }

                        double localSlowdown =
                            local.executionTimeMs /
                            baseline.executionTimeMs;

                        double globalSlowdown =
                            global.executionTimeMs /
                            baseline.executionTimeMs;

                        double localOverhead =
                            (localSlowdown - 1.0) * 100.0;

                        double globalOverhead =
                            (globalSlowdown - 1.0) * 100.0;
                        output
                            << config.experimentId << ","
                            << coreCount << ","
                            << addressCount << ","
                            << workloadToString(workload) << ","
                            << policyToString(policy) << ","
                            << workloadSeed << ","
                            << schedulingSeed << ","
                            << rep << ","
                            << operationCount << ","
                            << baseline.executionTimeMs << ","
                            << local.executionTimeMs << ","
                            << global.executionTimeMs << ","
                            << baseline.throughput() << ","
                            << local.throughput() << ","
                            << global.throughput() << ","
                            << localOverhead << ","
                            << globalOverhead << ","
                            << localSlowdown << ","
                            << globalSlowdown << ","
                            << local.totalViolations << ","
                            << global.totalViolations << "\n";

                        std::cout
                            << config.experimentId
                            << " | Local: "
                            << localSlowdown << "x"
                            << " | Global: "
                            << globalSlowdown << "x"
                            << "\n";

                        ++experimentCounter;
                    }
                }
            }
        }
    }

    output.close();

    if (!output) {

        std::cerr << "Failed to write CSV file\n";

        return 1;
    }

    std::cout << "\nExperiments completed: "
              << experimentCounter - 1 << "\n";

    std::cout << "Results saved to: "
              << outputPath << "\n";

    return 0;
}

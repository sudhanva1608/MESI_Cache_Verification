#include "../src/experiments/experiment_runner.h"
#include "../src/metrics/csv_exporter.h"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
std::vector<int> generateAddresses(std::size_t addressCount) {

    std::vector<int> addresses;

    for (std::size_t i = 0; i < addressCount; i++) {

        addresses.push_back(static_cast<int>((i + 1) * 100));
    }

    return addresses;
}
int main() {
    try {
        const std::vector<WorkloadPattern> workloads = {
            WorkloadPattern::Random,         WorkloadPattern::ReadIntensive,
            WorkloadPattern::WriteIntensive, WorkloadPattern::Hotspot,
            WorkloadPattern::PrivateAddress, WorkloadPattern::PingPong};

        const std::vector<SchedulingPolicy> policies = {
            SchedulingPolicy::Sequential, SchedulingPolicy::RoundRobin,
            SchedulingPolicy::Random};
        const std::vector<std::uint32_t> seeds = {42, 142, 242, 342, 442};
        const std::vector<std::size_t> coreCounts = {2, 4, 8};

        const std::vector<std::size_t> addressCounts = {8, 16, 32};
        const std::string outputPath = "results/metrics/expanded_results.csv";

        std::filesystem::create_directories("results/metrics");

        std::ofstream output(outputPath);

        if (!output.is_open()) {

            std::cerr << "Failed to open output file\n";

            return 1;
        }

        CSVExporter::writeHeader(output);
        std::size_t experimentNumber = 1;

        for (auto coreCount : coreCounts) {

            for (auto addressCount : addressCounts) {

                const auto addresses = generateAddresses(addressCount);

                for (auto seed : seeds) {

                    for (auto workload : workloads) {

                        for (auto policy : policies) {
                            ExperimentConfiguration config;

                            config.experimentId =
                                "EXP" + std::to_string(experimentNumber);

                            config.coreCount = coreCount;
                            config.operationCount = 10000;

                            config.addresses = addresses;

                            config.workload = workload;
                            config.schedulingPolicy = policy;

                            config.workloadSeed = seed;
                            config.schedulingSeed = seed + 1;

                            ExperimentMetrics metrics =
                                ExperimentRunner::run(config);

                            CSVExporter::writeRow(output, config, metrics);

                            std::cout << "Completed " << config.experimentId
                                      << "\n";

                            experimentNumber++;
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

        std::cout << "\nAll experiments completed successfully.\n"
                  << "Results saved to: " << outputPath << "\n";

        return 0;

    } catch (const std::exception &error) {

        std::cerr << "Experiment failed: " << error.what() << "\n";

        return 1;
    }
}

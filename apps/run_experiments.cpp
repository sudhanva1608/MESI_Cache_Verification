#include "../src/experiments/experiment_runner.h"
#include "../src/metrics/csv_exporter.h"
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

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
        const std::string outputPath = "results/metrics/multi_seed_results.csv";

        std::filesystem::create_directories("results/metrics");

        std::ofstream output(outputPath);

        if (!output.is_open()) {

            std::cerr << "Failed to open output file\n";

            return 1;
        }

        CSVExporter::writeHeader(output);
        std::size_t experimentNumber = 1;

        for (auto seed : seeds) {

            for (auto workload : workloads) {
                for (auto policy : policies) {

                    ExperimentConfiguration config;

                    config.experimentId =
                        "EXP" + std::to_string(experimentNumber);

                    config.coreCount = 2;
                    config.operationCount = 10000;

                    config.addresses = {100, 200};

                    config.workload = workload;
                    config.schedulingPolicy = policy;

                    config.workloadSeed = seed;
                    config.schedulingSeed = seed + 1;

                    ExperimentMetrics metrics = ExperimentRunner::run(config);

                    CSVExporter::writeRow(output, config, metrics);

                    std::cout << "Completed " << config.experimentId << "\n";

                    experimentNumber++;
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

#include "../src/experiments/exploration_experiment_runner.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

enum class ExplorationPattern {
    Independent,
    SharedReads,
    ConflictingWrites,
    Mixed,
    PingPong
};

// Convert workload pattern to a CSV-compatible name.
std::string patternName(ExplorationPattern pattern) {

    switch (pattern) {
        case ExplorationPattern::Independent:
            return "Independent";

        case ExplorationPattern::SharedReads:
            return "SharedReads";

        case ExplorationPattern::ConflictingWrites:
            return "ConflictingWrites";

        case ExplorationPattern::Mixed:
            return "Mixed";

        case ExplorationPattern::PingPong:
            return "PingPong";
    }

    throw std::invalid_argument("Unknown pattern");
}

// Generate a deterministic workload.
std::vector<MemoryOperation> generateWorkload(
    std::size_t coreCount,
    std::size_t operationsPerCore,
    ExplorationPattern pattern
) {

    std::vector<MemoryOperation> workload;

    workload.reserve(
        coreCount * operationsPerCore
    );

    for (std::size_t core = 0;
         core < coreCount;
         ++core) {

        for (std::size_t i = 0;
             i < operationsPerCore;
             ++i) {

            Operation operation = Operation::Write;
            int address = 100;

            int value = static_cast<int>(
                core * 100 + i + 1
            );

            switch (pattern) {

                case ExplorationPattern::Independent:
                    address = 100 +
                        static_cast<int>(core);
                    break;

                case ExplorationPattern::SharedReads:
                    operation = Operation::Read;
                    value = 0;
                    break;

                case ExplorationPattern::ConflictingWrites:
                    break;

                case ExplorationPattern::Mixed:
                    operation = (i % 2 == 0)
                        ? Operation::Write
                        : Operation::Read;

                    address = 100 +
                        static_cast<int>((core + i) % 2);
                    break;

                case ExplorationPattern::PingPong:
                    operation = ((core + i) % 2 == 0)
                        ? Operation::Write
                        : Operation::Read;
                    break;
            }

            if (operation == Operation::Read) {
                value = 0;
            }

            workload.push_back({
                core,
                operation,
                address,
                value
            });
        }
    }

    return workload;
}

} // namespace

int main() {

    try {

        std::filesystem::create_directories(
            "results/metrics"
        );

        std::ofstream output(
            "results/metrics/exploration_results.csv"
        );

        if (!output) {
            throw std::runtime_error(
                "Unable to create exploration CSV"
            );
        }

        output << std::setprecision(17);

        // CSV header.
        output
            << "experiment_id,"
            << "workload,"
            << "core_count,"
            << "operations_per_core,"
            << "total_operations,"
            << "max_schedules,"
            << "max_states,"
            << "exhaustive_schedules,"
            << "exhaustive_operations,"
            << "dfs_operations,"
            << "dfs_states_visited,"
            << "dfs_unique_states,"
            << "dfs_duplicate_states,"
            << "exhaustive_terminal_states,"
            << "dfs_terminal_states,"
            << "exhaustive_failed_schedules,"
            << "dfs_failed_states,"
            << "exhaustive_time_ms,"
            << "dfs_time_ms,"
            << "exhaustive_truncated,"
            << "dfs_truncated,"
            << "terminal_states_equivalent,"
            << "operation_reduction_percent,"
            << "speedup,"
            << "duplicate_rate_percent\n";

        const std::vector<ExplorationPattern> patterns = {
            ExplorationPattern::Independent,
            ExplorationPattern::SharedReads,
            ExplorationPattern::ConflictingWrites,
            ExplorationPattern::Mixed,
            ExplorationPattern::PingPong
        };

        std::size_t experimentCount = 0;

        for (std::size_t cores : {2, 3, 4}) {

            std::size_t maxOperationsPerCore =
                cores == 2 ? 6 :
                cores == 3 ? 3 : 2;

            for (std::size_t n = 1;
                 n <= maxOperationsPerCore;
                 ++n) {

                for (auto pattern : patterns) {

                    ExplorationExperimentConfiguration config;

                    config.experimentId =
                        patternName(pattern) + "_" +
                        std::to_string(cores) + "c_" +
                        std::to_string(n) + "ops";

                    config.coreCount = cores;

                    config.maxSchedules = 100000;
                    config.maxStates = 100000;

                    config.workload = generateWorkload(
                        cores,
                        n,
                        pattern
                    );

                    auto result =
                        ExplorationExperimentRunner::run(
                            config
                        );

                    const auto& m = result.metrics;

                    output
                        << config.experimentId << ","
                        << patternName(pattern) << ","
                        << cores << ","
                        << n << ","
                        << config.workload.size() << ","
                        << config.maxSchedules << ","
                        << config.maxStates << ","
                        << m.exhaustiveSchedules << ","
                        << m.exhaustiveOperations << ","
                        << m.dfsOperations << ","
                        << m.dfsStatesVisited << ","
                        << m.dfsUniqueStates << ","
                        << m.dfsDuplicateStates << ","
                        << m.exhaustiveTerminalStates << ","
                        << m.dfsTerminalStates << ","
                        << m.exhaustiveFailedSchedules << ","
                        << m.dfsFailedStates << ","
                        << m.exhaustiveTimeMs << ","
                        << m.dfsTimeMs << ","
                        << m.exhaustiveTruncated << ","
                        << m.dfsTruncated << ","
                        << m.terminalStatesEquivalent << ","
                        << m.operationReductionPercent() << ","
                        << m.speedup() << ","
                        << m.duplicateRatePercent() << "\n";

                    ++experimentCount;

                    std::cout
                        << "[" << experimentCount << "] "
                        << config.experimentId
                        << " | Reduction: "
                        << m.operationReductionPercent()
                        << "%"
                        << " | Equivalent: "
                        << m.terminalStatesEquivalent
                        << "\n";
                }
            }
        }

        output.close();

        if (!output) {
            throw std::runtime_error("CSV write failed");
        }

        std::cout
            << "\nCompleted "
            << experimentCount
            << " exploration experiments.\n";

        return 0;

    } catch (const std::exception& error) {

        std::cerr
            << "Experiment failed: "
            << error.what()
            << "\n";

        return 1;
    }
}
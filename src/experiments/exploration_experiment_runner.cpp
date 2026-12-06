#include "exploration_experiment_runner.h"

#include "../verification/state_space_explorer.h"
#include "../verification/dfs_explorer.h"

#include <chrono>

ExplorationExperimentResult
ExplorationExperimentRunner::run(
    const ExplorationExperimentConfiguration& config
) {

    ExplorationExperimentResult result;

    auto& metrics = result.metrics;

    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    // 1. Execute and time exhaustive exploration.
    auto exhaustiveStart =
        std::chrono::steady_clock::now();

    auto baseline = exhaustive.explore(
        config.workload,
        config.coreCount,
        config.initialMemoryValue,
        config.maxSchedules
    );

    auto exhaustiveEnd =
        std::chrono::steady_clock::now();

    // 2. Execute and time DFS exploration.
    auto dfsStart =
        std::chrono::steady_clock::now();

    auto optimized = dfs.explore(
        config.workload,
        config.coreCount,
        config.initialMemoryValue,
        config.maxStates
    );

    auto dfsEnd =
        std::chrono::steady_clock::now();

    // 3. Calculate elapsed time in milliseconds.
    metrics.exhaustiveTimeMs =
        std::chrono::duration<double, std::milli>(
            exhaustiveEnd - exhaustiveStart
        ).count();

    metrics.dfsTimeMs =
        std::chrono::duration<double, std::milli>(
            dfsEnd - dfsStart
        ).count();

    // 4. Collect operation execution counts.
    metrics.exhaustiveOperations =
        baseline.operationsExecuted;

    metrics.dfsOperations =
        optimized.operationsExecuted;

    // 5. Collect exploration statistics.
    metrics.exhaustiveSchedules =
        baseline.schedulesExplored;

    metrics.dfsStatesVisited =
        optimized.statesVisited;

    metrics.dfsUniqueStates =
        optimized.uniqueStates;

    metrics.dfsDuplicateStates =
        optimized.duplicateStates;

    // 6. Collect terminal-state statistics.
    metrics.exhaustiveTerminalStates =
        baseline.terminalSignatures.size();

    metrics.dfsTerminalStates =
        optimized.terminalSignatures.size();

    // 7. Collect verification failure counts.
    metrics.exhaustiveFailedSchedules =
        baseline.schedulesFailed;

    metrics.dfsFailedStates =
        optimized.failedStates;

    // 8. Record budget truncation.
    metrics.exhaustiveTruncated =
        baseline.truncated;

    metrics.dfsTruncated =
        optimized.truncated;

    // 9. Compare successful terminal-state sets.
    metrics.terminalStatesEquivalent =
        metrics.completeComparison() &&
        baseline.terminalSignatures ==
            optimized.terminalSignatures;

    return result;
}
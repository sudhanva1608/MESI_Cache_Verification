#ifndef EXPLORATION_METRICS_H
#define EXPLORATION_METRICS_H

#include <cstddef>

struct ExplorationMetrics {

    std::size_t exhaustiveOperations = 0;
    std::size_t dfsOperations = 0;

    std::size_t exhaustiveSchedules = 0;

    std::size_t dfsStatesVisited = 0;
    std::size_t dfsUniqueStates = 0;
    std::size_t dfsDuplicateStates = 0;

    std::size_t exhaustiveTerminalStates = 0;
    std::size_t dfsTerminalStates = 0;

    std::size_t exhaustiveFailedSchedules = 0;
    std::size_t dfsFailedStates = 0;

    double exhaustiveTimeMs = 0.0;
    double dfsTimeMs = 0.0;

    bool exhaustiveTruncated = false;
    bool dfsTruncated = false;

    bool terminalStatesEquivalent = false;

    bool completeComparison() const {
        return !exhaustiveTruncated &&
               !dfsTruncated;
    }

    double operationReductionPercent() const {

        if (exhaustiveOperations == 0) {
            return 0.0;
        }

        return (
            1.0 -
            static_cast<double>(dfsOperations) /
            exhaustiveOperations
        ) * 100.0;
    }

    double speedup() const {

        if (dfsTimeMs <= 0.0) {
            return 0.0;
        }

        return exhaustiveTimeMs / dfsTimeMs;
    }

    double duplicateRatePercent() const {

        if (dfsStatesVisited == 0) {
            return 0.0;
        }

        return (
            static_cast<double>(dfsDuplicateStates) /
            dfsStatesVisited
        ) * 100.0;
    }
};

#endif
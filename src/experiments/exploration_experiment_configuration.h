#ifndef EXPLORATION_EXPERIMENT_CONFIGURATION_H
#define EXPLORATION_EXPERIMENT_CONFIGURATION_H

#include <cstddef>
#include <string>
#include <vector>

#include "../simulator/memory_operation.h"

struct ExplorationExperimentConfiguration {

    std::string experimentId;

    std::vector<MemoryOperation> workload;

    std::size_t coreCount = 2;

    int initialMemoryValue = 0;

    std::size_t maxSchedules = 10000;

    std::size_t maxStates = 10000;
};

#endif
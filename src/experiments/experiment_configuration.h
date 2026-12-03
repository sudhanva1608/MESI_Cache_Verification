#ifndef EXPERIMENT_CONFIGURATION_H
#define EXPERIMENT_CONFIGURATION_H

#include <string>
#include <vector>
#include <cstddef>
#include <cstdint>

#include "../simulator/workload_pattern.h"
#include "../simulator/scheduling_policy.h"

struct ExperimentConfiguration {

    std::string experimentId;

    std::size_t coreCount = 4;

    std::size_t operationCount = 10000;

    std::vector<int> addresses = {
        100, 200, 300, 400
    };

    WorkloadPattern workload =
        WorkloadPattern::Random;

    SchedulingPolicy schedulingPolicy =
        SchedulingPolicy::Sequential;

    std::uint32_t workloadSeed = 42;

    std::uint32_t schedulingSeed = 43;
};

#endif

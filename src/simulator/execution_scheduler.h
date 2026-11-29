#ifndef EXECUTION_SCHEDULER_H
#define EXECUTION_SCHEDULER_H

#include <vector>
#include <cstddef>
#include <cstdint>
#include <random>

#include "memory_operation.h"
#include "scheduling_policy.h"

class ExecutionScheduler {
private:

    std::mt19937 randomEngine;

public:

    explicit ExecutionScheduler(std::uint32_t seed);

    std::vector<MemoryOperation> schedule(
        const std::vector<MemoryOperation>& workload,
        std::size_t coreCount,
        SchedulingPolicy policy
    );
};

#endif

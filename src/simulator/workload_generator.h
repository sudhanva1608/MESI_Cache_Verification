#ifndef WORKLOAD_GENERATOR_H
#define WORKLOAD_GENERATOR_H

#include <vector>
#include <cstddef>
#include <cstdint>
#include <random>

#include "memory_operation.h"
#include "workload_pattern.h"

class WorkloadGenerator {
private:

    std::mt19937 randomEngine;

public:

    explicit WorkloadGenerator(std::uint32_t seed);

    std::vector<MemoryOperation> generate(
        std::size_t coreCount,
        std::size_t operationCount,
        const std::vector<int>& addresses,
        double writeProbability = 0.5
    );

    std::vector<MemoryOperation> generate(
        std::size_t coreCount,
        std::size_t operationCount,
        const std::vector<int>& addresses,
        WorkloadPattern pattern
    );
};

#endif

#include "workload_generator.h"

#include <stdexcept>
#include <cmath>

WorkloadGenerator::WorkloadGenerator(
    std::uint32_t seed
) : randomEngine(seed) {
}

std::vector<MemoryOperation> WorkloadGenerator::generate(
    std::size_t coreCount,
    std::size_t operationCount,
    const std::vector<int>& addresses,
    double writeProbability
) {

    if (coreCount == 0) {
        throw std::invalid_argument(
            "Core count must be greater than zero"
        );
    }

    if (addresses.empty()) {
        throw std::invalid_argument(
            "Address list cannot be empty"
        );
    }

    if (!std::isfinite(writeProbability) ||
        writeProbability < 0.0 ||
        writeProbability > 1.0) {

        throw std::invalid_argument(
            "Write probability must be between 0 and 1"
        );
    }

    std::uniform_int_distribution<std::size_t>
        coreDistribution(0, coreCount - 1);

    std::uniform_int_distribution<std::size_t>
        addressDistribution(0, addresses.size() - 1);

    std::bernoulli_distribution
        operationDistribution(writeProbability);

    std::uniform_int_distribution<int>
        valueDistribution(1, 10000);

    std::vector<MemoryOperation> workload;

    workload.reserve(operationCount);

    for (std::size_t i = 0; i < operationCount; ++i) {

        MemoryOperation operation;

        operation.coreId =
            coreDistribution(randomEngine);

        operation.address =
            addresses[addressDistribution(randomEngine)];

        operation.operation =
            operationDistribution(randomEngine)
                ? Operation::Write
                : Operation::Read;

        operation.value =
            operation.operation == Operation::Write
                ? valueDistribution(randomEngine)
                : 0;

        workload.push_back(operation);
    }

    return workload;
}

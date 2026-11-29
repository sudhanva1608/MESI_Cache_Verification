#include "workload_generator.h"
#include <set>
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
std::vector<MemoryOperation> WorkloadGenerator::generate(
    std::size_t coreCount,
    std::size_t operationCount,
    const std::vector<int>& addresses,
    WorkloadPattern pattern
) {

    if (pattern == WorkloadPattern::PrivateAddress ||
        pattern == WorkloadPattern::Hotspot) {

        std::set<int> uniqueAddresses(
            addresses.begin(),
            addresses.end()
        );

        if (uniqueAddresses.size() != addresses.size()) {
            throw std::invalid_argument(
                "Workload pattern requires unique addresses"
            );
        }
    }

    switch (pattern) {

        case WorkloadPattern::Random:
            return generate(
                coreCount,
                operationCount,
                addresses,
                0.5
            );

        case WorkloadPattern::ReadIntensive:
            return generate(
                coreCount,
                operationCount,
                addresses,
                0.1
            );

        case WorkloadPattern::WriteIntensive:
            return generate(
                coreCount,
                operationCount,
                addresses,
                0.9
            );
        
                case WorkloadPattern::Hotspot: {

            auto workload = generate(
                coreCount,
                operationCount,
                addresses,
                0.5
            );

            if (addresses.size() == 1) {
                return workload;
            }

            std::bernoulli_distribution
                hotspotDistribution(0.8);

            std::uniform_int_distribution<std::size_t>
                otherAddressDistribution(
                    1, addresses.size() - 1
                );

            for (auto& operation : workload) {

                if (hotspotDistribution(randomEngine)) {

                    operation.address = addresses.front();

                } else {

                    operation.address = addresses[
                        otherAddressDistribution(randomEngine)
                    ];
                }
            }

            return workload;
        }
                case WorkloadPattern::PrivateAddress: {

            if (addresses.size() < coreCount) {
                throw std::invalid_argument(
                    "PrivateAddress requires one address per core"
                );
            }

            auto workload = generate(
                coreCount,
                operationCount,
                addresses,
                0.5
            );

            for (auto& operation : workload) {

                operation.address =
                    addresses[operation.coreId];
            }

            return workload;
        }
                case WorkloadPattern::PingPong: {

            if (coreCount < 2) {
                throw std::invalid_argument(
                    "PingPong requires at least two cores"
                );
            }

            if (addresses.empty()) {
                throw std::invalid_argument(
                    "Address list cannot be empty"
                );
            }

            std::uniform_int_distribution<int>
                valueDistribution(1, 10000);

            std::vector<MemoryOperation> workload;

            workload.reserve(operationCount);

            for (std::size_t i = 0;
                 i < operationCount; ++i) {

                MemoryOperation operation;

                operation.coreId = i % 2;

                operation.operation = Operation::Write;

                operation.address = addresses.front();

                operation.value =
                    valueDistribution(randomEngine);

                workload.push_back(operation);
            }

            return workload;
        }       
        default:
            throw std::invalid_argument(
                "Unsupported workload pattern"
            );
    }
        if (pattern == WorkloadPattern::PrivateAddress ||
        pattern == WorkloadPattern::Hotspot) {

        std::set<int> uniqueAddresses(
            addresses.begin(),
            addresses.end()
        );

        if (uniqueAddresses.size() != addresses.size()) {
            throw std::invalid_argument(
                "Workload pattern requires unique addresses"
            );
        }
    }
    
}

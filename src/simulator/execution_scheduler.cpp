#include "execution_scheduler.h"
#include <queue>	
#include <stdexcept>

ExecutionScheduler::ExecutionScheduler(
    std::uint32_t seed
) : randomEngine(seed) {
}

std::vector<MemoryOperation> ExecutionScheduler::schedule(
    const std::vector<MemoryOperation>& workload,
    std::size_t coreCount,
    SchedulingPolicy policy
) {

    if (coreCount == 0) {
        throw std::invalid_argument(
            "Core count must be greater than zero"
        );
    }

    for (const auto& operation : workload) {

        if (operation.coreId >= coreCount) {
            throw std::out_of_range(
                "Invalid core ID in workload"
            );
        }
    }

    switch (policy) {

        case SchedulingPolicy::Sequential:
            return workload;
                case SchedulingPolicy::RoundRobin: {

            std::vector<std::queue<MemoryOperation>>
                coreQueues(coreCount);

            for (const auto& operation : workload) {

                coreQueues[operation.coreId].push(
                    operation
                );
            }

            std::vector<MemoryOperation> scheduled;

            scheduled.reserve(workload.size());

            while (scheduled.size() < workload.size()) {

                for (std::size_t coreId = 0;
                     coreId < coreCount; ++coreId) {

                    if (!coreQueues[coreId].empty()) {

                        scheduled.push_back(
                            coreQueues[coreId].front()
                        );

                        coreQueues[coreId].pop();
                    }
                }
            }

            return scheduled;
        }
                case SchedulingPolicy::Random: {

            std::vector<std::queue<MemoryOperation>>
                coreQueues(coreCount);

            for (const auto& operation : workload) {

                coreQueues[operation.coreId].push(
                    operation
                );
            }

            std::vector<std::size_t> activeCores;

            for (std::size_t coreId = 0;
                 coreId < coreCount; ++coreId) {

                if (!coreQueues[coreId].empty()) {

                    activeCores.push_back(coreId);
                }
            }

            std::vector<MemoryOperation> scheduled;

            scheduled.reserve(workload.size());

            while (!activeCores.empty()) {

                std::uniform_int_distribution<std::size_t>
                    coreDistribution(
                        0, activeCores.size() - 1
                    );

                std::size_t selectedIndex =
                    coreDistribution(randomEngine);

                std::size_t coreId =
                    activeCores[selectedIndex];

                scheduled.push_back(
                    coreQueues[coreId].front()
                );

                coreQueues[coreId].pop();

                if (coreQueues[coreId].empty()) {

                    activeCores[selectedIndex] =
                        activeCores.back();

                    activeCores.pop_back();
                }
            }

            return scheduled;
        }

        default:
            throw std::invalid_argument(
                "Unsupported scheduling policy"
            );
    }
}

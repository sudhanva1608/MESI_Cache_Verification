#include "schedule_explorer.h"

#include <stdexcept>

std::vector<std::vector<MemoryOperation>>
ScheduleExplorer::enumerate(
    const std::vector<MemoryOperation>& workload,
    std::size_t coreCount,
    std::size_t maxSchedules
) const {
    if (coreCount == 0) {
        throw std::invalid_argument(
            "Core count must be greater than zero"
        );
    }
    std::vector<std::vector<MemoryOperation>>
        coreOperations(coreCount);
    for (const auto& operation : workload) {
        if (operation.coreId >= coreCount) {
            throw std::out_of_range(
                "Invalid core ID in workload"
            );
        }
        coreOperations[operation.coreId]
            .push_back(operation);
    }
    std::vector<std::size_t> positions(
        coreCount, 0
    );
    std::vector<MemoryOperation> currentSchedule;

    currentSchedule.reserve(workload.size());

    std::vector<std::vector<MemoryOperation>>
        schedules;

    backtrack(
        coreOperations,
        positions,
        currentSchedule,
        schedules,
        workload.size(),
        maxSchedules
    );

    return schedules;
}

void ScheduleExplorer::backtrack(
    const std::vector<std::vector<MemoryOperation>>&
        coreOperations,

    std::vector<std::size_t>& positions,

    std::vector<MemoryOperation>& currentSchedule,

    std::vector<std::vector<MemoryOperation>>&
        schedules,

    std::size_t totalOperations,

    std::size_t maxSchedules
) const {

    // 1. Respect the exploration limit.
    if (schedules.size() >= maxSchedules) {
        return;
    }

    // 2. Base case: complete schedule.
    if (currentSchedule.size() == totalOperations) {

        schedules.push_back(currentSchedule);

        return;
    }

    // 3. Explore each possible core.
    for (std::size_t i = 0;
         i < coreOperations.size(); ++i) {

        // Skip exhausted cores.
        if (positions[i] == coreOperations[i].size()) {
            continue;
        }

        // 4. CHOOSE
        currentSchedule.push_back(
            coreOperations[i][positions[i]]
        );

        ++positions[i];

        // 5. EXPLORE
        backtrack(
            coreOperations,
            positions,
            currentSchedule,
            schedules,
            totalOperations,
            maxSchedules
        );

        // 6. UNDO
        --positions[i];

        currentSchedule.pop_back();

        // Stop exploring when the limit is reached.
        if (schedules.size() >= maxSchedules) {
            return;
        }
    }
}
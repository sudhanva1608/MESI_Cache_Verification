#ifndef SCHEDULE_EXPLORER_H
#define SCHEDULE_EXPLORER_H

#include <cstddef>
#include <vector>

#include "../simulator/memory_operation.h"

class ScheduleExplorer {
private:

    void backtrack(
        const std::vector<std::vector<MemoryOperation>>&
            coreOperations,
        std::vector<std::size_t>& positions,
        std::vector<MemoryOperation>& currentSchedule,
        std::vector<std::vector<MemoryOperation>>&
            schedules,
        std::size_t totalOperations,
        std::size_t maxSchedules
    ) const;

public:

    std::vector<std::vector<MemoryOperation>> enumerate(
        const std::vector<MemoryOperation>& workload,
        std::size_t coreCount,
        std::size_t maxSchedules = 1000
    ) const;
};

#endif
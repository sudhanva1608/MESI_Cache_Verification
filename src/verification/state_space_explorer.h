#ifndef STATE_SPACE_EXPLORER_H
#define STATE_SPACE_EXPLORER_H

#include <cstddef>
#include <vector>

#include "schedule_explorer.h"
#include "exploration_result.h"

class StateSpaceExplorer {
private:
    ScheduleExplorer scheduleExplorer;

public:
    ExplorationResult explore(
        const std::vector<MemoryOperation>& workload,
        std::size_t coreCount,
        int initialMemoryValue = 0,
        std::size_t maxSchedules = 1000
    ) const;
};

#endif
#ifndef DFS_EXPLORER_H
#define DFS_EXPLORER_H

#include <cstddef>
#include <vector>
#include <set>
#include <string>
#include <unordered_set>

#include "dfs_exploration_result.h"
#include "../simulator/memory_operation.h"

class DFSExplorer {
    void dfs(
    const std::vector<std::vector<MemoryOperation>>& coreOperations,
    std::vector<std::size_t>& positions,
    std::vector<MemoryOperation>& prefix,
    const std::set<int>& addresses,
    std::unordered_set<std::string>& visitedStates,
    DFSExplorationResult& result,
    int initialMemoryValue,
    std::size_t maxStates
) const;

public:

    DFSExplorationResult explore(
        const std::vector<MemoryOperation>& workload,
        std::size_t coreCount,
        int initialMemoryValue = 0,
        std::size_t maxStates = 1000
    ) const;
};

#endif

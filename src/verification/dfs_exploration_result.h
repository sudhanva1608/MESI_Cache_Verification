#ifndef DFS_EXPLORATION_RESULT_H
#define DFS_EXPLORATION_RESULT_H

#include <cstddef>
#include <vector>
#include <set>
#include <string>

#include "exploration_result.h"

struct DFSExplorationResult {
    std::size_t statesVisited = 0;
    std::size_t uniqueStates = 0;
    std::size_t duplicateStates = 0;
    std::size_t terminalStates = 0;
    std::size_t failedStates = 0;
    std::size_t operationsExecuted = 0;
    std::size_t maximumDepth = 0;
    std::set<std::string> terminalSignatures;

    std::vector<Counterexample> counterexamples;

    bool truncated = false;
};

#endif

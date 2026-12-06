#ifndef EXPLORATION_RESULT_H
#define EXPLORATION_RESULT_H

#include <cstddef>
#include <vector>
#include <set>
#include <string>

#include "verification_record.h"

struct Counterexample {
    std::size_t scheduleIndex;
    std::vector<MemoryOperation> schedule;
    VerificationRecord failure;
};

struct ExplorationResult {
    std::size_t schedulesExplored = 0;
    std::size_t schedulesPassed = 0;
    std::size_t schedulesFailed = 0;
    std::size_t operationsExecuted = 0;

    std::vector<Counterexample> counterexamples;
    std::set<std::string> terminalSignatures;

    bool truncated = false;
};

#endif
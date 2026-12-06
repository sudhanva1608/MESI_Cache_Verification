#include <gtest/gtest.h>

#include "../../src/verification/dfs_explorer.h"
#include "../../src/verification/state_space_explorer.h"

namespace {

// Generate independent writes on two private addresses.
std::vector<MemoryOperation> generateIndependentWorkload(
    std::size_t operationsPerCore
) {
    std::vector<MemoryOperation> workload;

    for (std::size_t coreId = 0; coreId < 2; ++coreId) {

        int address = 100 + static_cast<int>(coreId);

        for (std::size_t i = 0; i < operationsPerCore; ++i) {

            workload.push_back({
                coreId,
                Operation::Write,
                address,
                static_cast<int>(i + 1)
            });
        }
    }

    return workload;
}

}

// TEST 1 - Compare both explorers for one operation per core.
TEST(ExplorationComparisonTest, OneOperationPerCore) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    auto workload = generateIndependentWorkload(1);

    auto baseline = exhaustive.explore(workload, 2);
    auto optimized = dfs.explore(workload, 2);

    EXPECT_EQ(baseline.schedulesExplored, 2);
    EXPECT_EQ(baseline.schedulesPassed, 2);
    EXPECT_EQ(baseline.operationsExecuted, 4);

    EXPECT_EQ(optimized.statesVisited, 5);
    EXPECT_EQ(optimized.uniqueStates, 4);
    EXPECT_EQ(optimized.duplicateStates, 1);
    EXPECT_EQ(optimized.terminalStates, 1);
    EXPECT_EQ(optimized.operationsExecuted, 6);

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}

// TEST 2 - Verify prefix replay overhead for small workloads.
TEST(ExplorationComparisonTest, TwoOperationsPerCore) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    auto workload = generateIndependentWorkload(2);

    auto baseline = exhaustive.explore(workload, 2);
    auto optimized = dfs.explore(workload, 2);

    EXPECT_EQ(baseline.schedulesExplored, 6);
    EXPECT_EQ(baseline.operationsExecuted, 24);

    EXPECT_EQ(optimized.statesVisited, 13);
    EXPECT_EQ(optimized.uniqueStates, 9);
    EXPECT_EQ(optimized.duplicateStates, 4);
    EXPECT_EQ(optimized.operationsExecuted, 30);

    EXPECT_GT(
        optimized.operationsExecuted,
        baseline.operationsExecuted
    );

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}

// TEST 3 - Verify DFS reduces execution work for larger workloads.
TEST(ExplorationComparisonTest, FourOperationsPerCore) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    auto workload = generateIndependentWorkload(4);

    auto baseline = exhaustive.explore(workload, 2);
    auto optimized = dfs.explore(workload, 2);

    EXPECT_EQ(baseline.schedulesExplored, 70);
    EXPECT_EQ(baseline.operationsExecuted, 560);

    EXPECT_EQ(optimized.statesVisited, 41);
    EXPECT_EQ(optimized.uniqueStates, 25);
    EXPECT_EQ(optimized.duplicateStates, 16);
    EXPECT_EQ(optimized.operationsExecuted, 180);

    EXPECT_LT(
        optimized.operationsExecuted,
        baseline.operationsExecuted
    );

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}

// TEST 4 - Verify exploration reduction across many interleavings.
TEST(ExplorationComparisonTest, SixOperationsPerCore) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    auto workload = generateIndependentWorkload(6);

    auto baseline = exhaustive.explore(
        workload, 2, 0, 1000
    );

    auto optimized = dfs.explore(
        workload, 2, 0, 1000
    );

    EXPECT_EQ(baseline.schedulesExplored, 924);
    EXPECT_EQ(baseline.operationsExecuted, 11088);

    EXPECT_EQ(optimized.statesVisited, 85);
    EXPECT_EQ(optimized.uniqueStates, 49);
    EXPECT_EQ(optimized.duplicateStates, 36);
    EXPECT_EQ(optimized.terminalStates, 1);
    EXPECT_EQ(optimized.operationsExecuted, 546);

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}
// TEST 5 - Verify terminal-state equivalence for independent writes.
TEST(ExplorationComparisonTest, IndependentTerminalEquivalence) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    auto workload = generateIndependentWorkload(4);

    auto baseline = exhaustive.explore(workload, 2);
    auto optimized = dfs.explore(workload, 2);

    EXPECT_EQ(baseline.schedulesPassed, 70);
    EXPECT_EQ(baseline.terminalSignatures.size(), 1);
    EXPECT_EQ(optimized.terminalSignatures.size(), 1);

    EXPECT_EQ(
        baseline.terminalSignatures,
        optimized.terminalSignatures
    );

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}

// TEST 6 - Verify preservation of conflicting terminal states.
TEST(ExplorationComparisonTest, ConflictingTerminalEquivalence) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 100, 800}
    };

    auto baseline = exhaustive.explore(workload, 2);
    auto optimized = dfs.explore(workload, 2);

    EXPECT_EQ(baseline.schedulesPassed, 2);
    EXPECT_EQ(baseline.terminalSignatures.size(), 2);
    EXPECT_EQ(optimized.terminalSignatures.size(), 2);

    EXPECT_EQ(
        baseline.terminalSignatures,
        optimized.terminalSignatures
    );

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}

// TEST 7 - Verify terminal-state equivalence for shared reads.
TEST(ExplorationComparisonTest, SharedReadTerminalEquivalence) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Read, 100, 0},
        {1, Operation::Read, 100, 0},
        {2, Operation::Read, 100, 0}
    };

    auto baseline = exhaustive.explore(workload, 3);
    auto optimized = dfs.explore(workload, 3);

    EXPECT_EQ(baseline.schedulesPassed, 6);
    EXPECT_EQ(baseline.terminalSignatures.size(), 1);
    EXPECT_EQ(optimized.terminalSignatures.size(), 1);

    EXPECT_EQ(
        baseline.terminalSignatures,
        optimized.terminalSignatures
    );

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}

// TEST 8 - Verify equivalence across mixed multicore operations.
TEST(ExplorationComparisonTest, MixedTerminalEquivalence) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 200, 0},
        {1, Operation::Read, 100, 0},
        {1, Operation::Write, 200, 800},
        {2, Operation::Write, 100, 900},
        {2, Operation::Read, 200, 0}
    };

    auto baseline = exhaustive.explore(
        workload, 3, 0, 10000
    );

    auto optimized = dfs.explore(
        workload, 3, 0, 10000
    );

    EXPECT_EQ(baseline.schedulesPassed, 90);

    EXPECT_FALSE(baseline.terminalSignatures.empty());

    EXPECT_EQ(
        baseline.terminalSignatures,
        optimized.terminalSignatures
    );

    EXPECT_EQ(
        optimized.terminalStates,
        optimized.terminalSignatures.size()
    );

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}

// TEST 9 - Verify equivalence for an empty workload.
TEST(ExplorationComparisonTest, EmptyTerminalEquivalence) {
    StateSpaceExplorer exhaustive;
    DFSExplorer dfs;

    std::vector<MemoryOperation> workload;

    auto baseline = exhaustive.explore(workload, 2);
    auto optimized = dfs.explore(workload, 2);

    EXPECT_EQ(baseline.schedulesPassed, 1);
    EXPECT_EQ(baseline.terminalSignatures.size(), 1);
    EXPECT_EQ(optimized.terminalSignatures.size(), 1);

    EXPECT_EQ(
        baseline.terminalSignatures,
        optimized.terminalSignatures
    );

    EXPECT_EQ(baseline.schedulesFailed, 0);
    EXPECT_EQ(optimized.failedStates, 0);

    EXPECT_FALSE(baseline.truncated);
    EXPECT_FALSE(optimized.truncated);
}
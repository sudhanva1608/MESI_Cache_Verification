#include <gtest/gtest.h>

#include "../../src/verification/dfs_explorer.h"

// TEST 1 - Verify exploration of an empty workload.
TEST(DFSExplorerTest, EmptyWorkload) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload;

    auto result = explorer.explore(workload, 2);

    EXPECT_EQ(result.statesVisited, 1);
    EXPECT_EQ(result.uniqueStates, 1);
    EXPECT_EQ(result.duplicateStates, 0);
    EXPECT_EQ(result.terminalStates, 1);
    EXPECT_EQ(result.failedStates, 0);
    EXPECT_EQ(result.operationsExecuted, 0);
    EXPECT_EQ(result.maximumDepth, 0);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

// TEST 2 - Verify single-core execution without duplicate states.
TEST(DFSExplorerTest, SingleCoreWorkload) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 100, 0},
        {0, Operation::Write, 100, 800}
    };

    auto result = explorer.explore(workload, 1);

    EXPECT_EQ(result.statesVisited, 4);
    EXPECT_EQ(result.uniqueStates, 4);
    EXPECT_EQ(result.duplicateStates, 0);
    EXPECT_EQ(result.terminalStates, 1);
    EXPECT_EQ(result.failedStates, 0);
    EXPECT_EQ(result.operationsExecuted, 6);
    EXPECT_EQ(result.maximumDepth, 3);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

// TEST 3 - Verify merging of equivalent states from independent writes.
TEST(DFSExplorerTest, IndependentWritesMerge) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 200, 800}
    };

    auto result = explorer.explore(workload, 2);

    EXPECT_EQ(result.statesVisited, 5);
    EXPECT_EQ(result.uniqueStates, 4);
    EXPECT_EQ(result.duplicateStates, 1);
    EXPECT_EQ(result.terminalStates, 1);
    EXPECT_EQ(result.failedStates, 0);
    EXPECT_EQ(result.operationsExecuted, 6);
    EXPECT_EQ(result.maximumDepth, 2);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

// TEST 4 - Verify preservation of distinct states from conflicting writes.
TEST(DFSExplorerTest, ConflictingWritesRemainDistinct) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 100, 800}
    };

    auto result = explorer.explore(workload, 2);

    EXPECT_EQ(result.statesVisited, 5);
    EXPECT_EQ(result.uniqueStates, 5);
    EXPECT_EQ(result.duplicateStates, 0);
    EXPECT_EQ(result.terminalStates, 2);
    EXPECT_EQ(result.failedStates, 0);
    EXPECT_EQ(result.operationsExecuted, 6);
    EXPECT_EQ(result.maximumDepth, 2);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}
// TEST 5 - Verify pruning of an equivalent intermediate state.
TEST(DFSExplorerTest, IntermediateStatePruning) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Write, 100, 600},
        {1, Operation::Write, 200, 800}
    };

    auto result = explorer.explore(workload, 2);

    EXPECT_EQ(result.statesVisited, 8);
    EXPECT_EQ(result.uniqueStates, 6);
    EXPECT_EQ(result.duplicateStates, 2);
    EXPECT_EQ(result.terminalStates, 1);
    EXPECT_EQ(result.failedStates, 0);
    EXPECT_EQ(result.operationsExecuted, 14);
    EXPECT_EQ(result.maximumDepth, 3);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

// TEST 6 - Verify immediate truncation with a zero state budget.
TEST(DFSExplorerTest, ZeroStateBudget) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500}
    };

    auto result = explorer.explore(workload, 1, 0, 0);

    EXPECT_EQ(result.statesVisited, 0);
    EXPECT_EQ(result.uniqueStates, 0);
    EXPECT_EQ(result.duplicateStates, 0);
    EXPECT_EQ(result.terminalStates, 0);
    EXPECT_EQ(result.failedStates, 0);
    EXPECT_EQ(result.operationsExecuted, 0);
    EXPECT_EQ(result.maximumDepth, 0);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_TRUE(result.truncated);
}

// TEST 7 - Verify exploration stops at the specified state budget.
TEST(DFSExplorerTest, LimitedStateBudget) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 200, 800}
    };

    auto result = explorer.explore(workload, 2, 0, 3);

    EXPECT_EQ(result.statesVisited, 3);
    EXPECT_EQ(result.uniqueStates, 3);
    EXPECT_EQ(result.duplicateStates, 0);
    EXPECT_EQ(result.terminalStates, 1);
    EXPECT_EQ(result.failedStates, 0);
    EXPECT_EQ(result.operationsExecuted, 3);
    EXPECT_EQ(result.maximumDepth, 2);

    EXPECT_TRUE(result.truncated);
}

// TEST 8 - Verify exact state budget does not cause false truncation.
TEST(DFSExplorerTest, ExactStateBudget) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 200, 800}
    };

    auto result = explorer.explore(workload, 2, 0, 5);

    EXPECT_EQ(result.statesVisited, 5);
    EXPECT_EQ(result.uniqueStates, 4);
    EXPECT_EQ(result.duplicateStates, 1);
    EXPECT_EQ(result.terminalStates, 1);
    EXPECT_EQ(result.operationsExecuted, 6);

    EXPECT_FALSE(result.truncated);
}

// TEST 9 - Verify rejection of an invalid core count.
TEST(DFSExplorerTest, ZeroCoreCount) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload;

    EXPECT_THROW(
        explorer.explore(workload, 0),
        std::invalid_argument
    );
}

// TEST 10 - Verify rejection of an invalid workload core ID.
TEST(DFSExplorerTest, InvalidCoreId) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {2, Operation::Write, 100, 500}
    };

    EXPECT_THROW(
        explorer.explore(workload, 2),
        std::out_of_range
    );
}

// TEST 11 - Verify independent results across repeated explorations.
TEST(DFSExplorerTest, RepeatedExploration) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 200, 800}
    };

    auto first = explorer.explore(workload, 2);
    auto second = explorer.explore(workload, 2);

    EXPECT_EQ(first.statesVisited, 5);
    EXPECT_EQ(first.statesVisited, second.statesVisited);
    EXPECT_EQ(first.uniqueStates, second.uniqueStates);
    EXPECT_EQ(first.duplicateStates, second.duplicateStates);
    EXPECT_EQ(first.terminalStates, second.terminalStates);
    EXPECT_EQ(first.failedStates, second.failedStates);
    EXPECT_EQ(first.operationsExecuted, second.operationsExecuted);
    EXPECT_EQ(first.maximumDepth, second.maximumDepth);

    EXPECT_FALSE(first.truncated);
    EXPECT_FALSE(second.truncated);
}

// TEST 12 - Verify state accounting across a mixed multicore workload.
TEST(DFSExplorerTest, StateAccountingConsistency) {
    DFSExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 200, 0},
        {1, Operation::Read, 100, 0},
        {1, Operation::Write, 200, 800},
        {2, Operation::Write, 100, 900},
        {2, Operation::Read, 200, 0}
    };

    auto result = explorer.explore(workload, 3, 0, 10000);

    EXPECT_EQ(
        result.statesVisited,
        result.uniqueStates +
        result.duplicateStates +
        result.failedStates
    );

    EXPECT_GT(result.uniqueStates, 0);
    EXPECT_GT(result.terminalStates, 0);
    EXPECT_LE(result.terminalStates, result.uniqueStates);
    EXPECT_EQ(result.maximumDepth, workload.size());
    EXPECT_EQ(result.failedStates, 0);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}
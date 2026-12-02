#include <gtest/gtest.h>

#include "../../src/verification/state_space_explorer.h"
#include <stdexcept>

// TEST 1 - Single core exploration
TEST(StateSpaceExplorerTest, ExploresSingleCore) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 100, 0},
        {0, Operation::Write, 200, 800}
    };

    auto result = explorer.explore(workload, 1);

    EXPECT_EQ(result.schedulesExplored, 1u);
    EXPECT_EQ(result.schedulesPassed, 1u);
    EXPECT_EQ(result.schedulesFailed, 0u);
    EXPECT_EQ(result.operationsExecuted, 3u);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

// TEST 2 - Exploration with multiple cores and interleaving
TEST(StateSpaceExplorerTest, ExploresAllSixSchedules) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 200, 0},
        {1, Operation::Write, 200, 800},
        {1, Operation::Read, 100, 0}
    };

    auto result = explorer.explore(workload, 2);

    EXPECT_EQ(result.schedulesExplored, 6u);
    EXPECT_EQ(result.schedulesPassed, 6u);
    EXPECT_EQ(result.schedulesFailed, 0u);
    EXPECT_EQ(result.operationsExecuted, 24u);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

//TEST 3 - Truncated exploration due to schedule limit
TEST(StateSpaceExplorerTest, DetectsTruncatedExploration) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 200, 0},
        {1, Operation::Write, 200, 800},
        {1, Operation::Read, 100, 0}
    };

    auto result = explorer.explore(
        workload, 2, 0, 3
    );

    EXPECT_EQ(result.schedulesExplored, 3u);
    EXPECT_EQ(result.schedulesPassed, 3u);
    EXPECT_EQ(result.schedulesFailed, 0u);
    EXPECT_EQ(result.operationsExecuted, 12u);

    EXPECT_TRUE(result.truncated);
}

// TEST 4 - Exact Schedule Limit Exploration
TEST(StateSpaceExplorerTest, ExactLimitIsNotTruncated) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 200, 0},
        {1, Operation::Write, 200, 800},
        {1, Operation::Read, 100, 0}
    };

    auto result = explorer.explore(
        workload, 2, 0, 6
    );

    EXPECT_EQ(result.schedulesExplored, 6u);
    EXPECT_EQ(result.schedulesPassed, 6u);
    EXPECT_EQ(result.operationsExecuted, 24u);

    EXPECT_FALSE(result.truncated);
}

// TEST 5 - Three Cores Exploration
TEST(StateSpaceExplorerTest, ExploresThreeCores) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {0, Operation::Read, 200, 0},

        {1, Operation::Write, 200, 20},
        {1, Operation::Read, 100, 0},

        {2, Operation::Write, 100, 30},
        {2, Operation::Read, 200, 0}
    };

    auto result = explorer.explore(workload, 3);

    EXPECT_EQ(result.schedulesExplored, 90u);
    EXPECT_EQ(result.schedulesPassed, 90u);
    EXPECT_EQ(result.schedulesFailed, 0u);
    EXPECT_EQ(result.operationsExecuted, 540u);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

// Test 6 — Four cores competing for the same address
TEST(StateSpaceExplorerTest, ExploresFourCoreContention) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {1, Operation::Write, 100, 20},
        {2, Operation::Write, 100, 30},
        {3, Operation::Write, 100, 40}
    };

    auto result = explorer.explore(workload, 4);

    EXPECT_EQ(result.schedulesExplored, 24u);
    EXPECT_EQ(result.schedulesPassed, 24u);
    EXPECT_EQ(result.schedulesFailed, 0u);
    EXPECT_EQ(result.operationsExecuted, 96u);

    EXPECT_TRUE(result.counterexamples.empty());
    EXPECT_FALSE(result.truncated);
}

//TEST 7 - Empty workload 
TEST(StateSpaceExplorerTest, HandlesEmptyWorkload) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload;

    auto result = explorer.explore(workload, 2);

    EXPECT_EQ(result.schedulesExplored, 1u);
    EXPECT_EQ(result.schedulesPassed, 1u);
    EXPECT_EQ(result.schedulesFailed, 0u);
    EXPECT_EQ(result.operationsExecuted, 0u);

    EXPECT_FALSE(result.truncated);
}

// TEST 8 - Zero Exploration Budget
TEST(StateSpaceExplorerTest, HandlesZeroScheduleLimit) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10}
    };

    auto result = explorer.explore(workload, 1, 0, 0);

    EXPECT_EQ(result.schedulesExplored, 0u);
    EXPECT_EQ(result.schedulesPassed, 0u);
    EXPECT_EQ(result.schedulesFailed, 0u);
    EXPECT_EQ(result.operationsExecuted, 0u);

    EXPECT_TRUE(result.truncated);
}

// TEST 9 - Invalid Core ID
TEST(StateSpaceExplorerTest, RejectsInvalidCoreId) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {2, Operation::Write, 100, 10}
    };

    EXPECT_THROW(
        explorer.explore(workload, 2),
        std::out_of_range
    );
}
 // TEST 10 - No Cores
 TEST(StateSpaceExplorerTest, RejectsZeroCores) {

    StateSpaceExplorer explorer;

    std::vector<MemoryOperation> workload;

    EXPECT_THROW(
        explorer.explore(workload, 0),
        std::invalid_argument
    );
}

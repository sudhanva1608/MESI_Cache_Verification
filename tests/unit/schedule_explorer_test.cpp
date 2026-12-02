#include <gtest/gtest.h>

#include <set>

#include "../../src/verification/schedule_explorer.h"

// TEST 1 - Single core with three operations has only one legal execution ordering.
TEST(ScheduleExplorerTest, EnumeratesSingleCore) {

    ScheduleExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 100, 0},
        {0, Operation::Write, 200, 800}
    };

    auto schedules = explorer.enumerate(workload, 1);

    ASSERT_EQ(schedules.size(), 1u);
    ASSERT_EQ(schedules[0].size(), 3u);

    for (std::size_t i = 0; i < workload.size(); ++i) {

        EXPECT_EQ(schedules[0][i].coreId,
                  workload[i].coreId);

        EXPECT_EQ(schedules[0][i].operation,
                  workload[i].operation);

        EXPECT_EQ(schedules[0][i].address,
                  workload[i].address);

        EXPECT_EQ(schedules[0][i].value,
                  workload[i].value);
    }
}
// Test 2 — Two cores, one operation each
TEST(ScheduleExplorerTest, EnumeratesTwoCoreSchedules) {

    ScheduleExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Read, 100, 0}
    };

    auto schedules = explorer.enumerate(workload, 2);

    ASSERT_EQ(schedules.size(), 2u);

    ASSERT_EQ(schedules[0].size(), 2u);
    ASSERT_EQ(schedules[1].size(), 2u);

    EXPECT_EQ(schedules[0][0].coreId, 0u);
    EXPECT_EQ(schedules[0][1].coreId, 1u);

    EXPECT_EQ(schedules[1][0].coreId, 1u);
    EXPECT_EQ(schedules[1][1].coreId, 0u);
}

// Test 3 — Two cores, two operations each
TEST(ScheduleExplorerTest, EnumeratesSixInterleavings) {

    ScheduleExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 500},
        {0, Operation::Read, 200, 0},
        {1, Operation::Write, 200, 800},
        {1, Operation::Read, 100, 0}
    };

    auto schedules = explorer.enumerate(workload, 2);

    ASSERT_EQ(schedules.size(), 6u);

    for (const auto& schedule : schedules) {
        EXPECT_EQ(schedule.size(), 4u);
    }
}

// TEST 4 - Preseving the order of operations within each core
TEST(ScheduleExplorerTest, PreservesPerCoreOrder) {

    ScheduleExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {0, Operation::Write, 100, 20},
        {1, Operation::Write, 200, 30},
        {1, Operation::Write, 200, 40}
    };

    auto schedules = explorer.enumerate(workload, 2);

    ASSERT_EQ(schedules.size(), 6u);

    for (const auto& schedule : schedules) {

        std::vector<int> core0Values;
        std::vector<int> core1Values;

        for (const auto& operation : schedule) {

            if (operation.coreId == 0) {
                core0Values.push_back(operation.value);
            } else {
                core1Values.push_back(operation.value);
            }
        }

        EXPECT_EQ(
            core0Values,
            (std::vector<int>{10, 20})
        );

        EXPECT_EQ(
            core1Values,
            (std::vector<int>{30, 40})
        );
    }
}

//TEST 5 - Limit the number of schedules returned
TEST(ScheduleExplorerTest, RespectsScheduleLimit) {

    ScheduleExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {0, Operation::Write, 100, 20},
        {1, Operation::Write, 200, 30},
        {1, Operation::Write, 200, 40}
    };

    auto schedules = explorer.enumerate(
        workload, 2, 3
    );

    EXPECT_EQ(schedules.size(), 3u);
}

// TEST 6 - Ensure that the generated schedules are unique
TEST(ScheduleExplorerTest, GeneratesUniqueSchedules) {

    ScheduleExplorer explorer;

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {0, Operation::Write, 100, 20},
        {1, Operation::Write, 200, 30},
        {1, Operation::Write, 200, 40}
    };

    auto schedules = explorer.enumerate(workload, 2);

    std::set<std::vector<std::size_t>> uniqueSchedules;

    for (const auto& schedule : schedules) {

        std::vector<std::size_t> coreOrder;

        for (const auto& operation : schedule) {
            coreOrder.push_back(operation.coreId);
        }

        uniqueSchedules.insert(coreOrder);
    }

    EXPECT_EQ(schedules.size(), 6u);
    EXPECT_EQ(uniqueSchedules.size(), 6u);
}

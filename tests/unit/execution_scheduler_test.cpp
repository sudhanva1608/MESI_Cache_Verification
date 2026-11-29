#include <gtest/gtest.h>
#include <stdexcept>

#include "../../src/simulator/execution_scheduler.h"

TEST(ExecutionSchedulerTest, SequentialPreservesOriginalOrder) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {0, Operation::Write, 100, 20},
        {1, Operation::Read, 100, 0},
        {2, Operation::Write, 200, 30}
    };

    auto scheduled = scheduler.schedule(
        workload,
        3,
        SchedulingPolicy::Sequential
    );

    ASSERT_EQ(scheduled.size(), workload.size());

    for (std::size_t i = 0; i < workload.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(scheduled[i].coreId, workload[i].coreId);

        EXPECT_EQ(
            scheduled[i].operation,
            workload[i].operation
        );

        EXPECT_EQ(scheduled[i].address, workload[i].address);

        EXPECT_EQ(scheduled[i].value, workload[i].value);
    }
}

TEST(ExecutionSchedulerTest, RoundRobinSchedulesInRotation) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {0, Operation::Write, 100, 20},
        {1, Operation::Write, 100, 30},
        {1, Operation::Write, 100, 40},
        {2, Operation::Write, 100, 50},
        {2, Operation::Write, 100, 60}
    };

    auto scheduled = scheduler.schedule(
        workload,
        3,
        SchedulingPolicy::RoundRobin
    );

    ASSERT_EQ(scheduled.size(), 6);

    std::vector<std::size_t> expectedCores = {
        0, 1, 2, 0, 1, 2
    };

    std::vector<int> expectedValues = {
        10, 30, 50, 20, 40, 60
    };

    for (std::size_t i = 0; i < scheduled.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(scheduled[i].coreId, expectedCores[i]);

        EXPECT_EQ(scheduled[i].value, expectedValues[i]);

        EXPECT_EQ(scheduled[i].operation, Operation::Write);

        EXPECT_EQ(scheduled[i].address, 100);
    }
}
TEST(ExecutionSchedulerTest, RandomPreservesOperationCount) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload;

    for (std::size_t i = 0; i < 1000; ++i) {

        workload.push_back({
            i % 4,
            Operation::Write,
            100,
            static_cast<int>(i)
        });
    }

    auto scheduled = scheduler.schedule(
        workload,
        4,
        SchedulingPolicy::Random
    );

    ASSERT_EQ(scheduled.size(), workload.size());

    std::vector<bool> seen(workload.size(), false);

    for (const auto& operation : scheduled) {

        ASSERT_GE(operation.value, 0);

        ASSERT_LT(
            static_cast<std::size_t>(operation.value),
            workload.size()
        );

        EXPECT_FALSE(seen[operation.value]);

        seen[operation.value] = true;

        EXPECT_EQ(
            operation.coreId,
            workload[operation.value].coreId
        );

        EXPECT_EQ(operation.operation, Operation::Write);
        EXPECT_EQ(operation.address, 100);
    }

    for (bool present : seen) {
        EXPECT_TRUE(present);
    }
}

TEST(ExecutionSchedulerTest, SameSeedProducesSameSchedule) {

    ExecutionScheduler scheduler1(42);
    ExecutionScheduler scheduler2(42);

    std::vector<MemoryOperation> workload;

    for (std::size_t i = 0; i < 1000; ++i) {

        workload.push_back({
            i % 4,
            Operation::Write,
            100,
            static_cast<int>(i)
        });
    }

    auto schedule1 = scheduler1.schedule(
        workload,
        4,
        SchedulingPolicy::Random
    );

    auto schedule2 = scheduler2.schedule(
        workload,
        4,
        SchedulingPolicy::Random
    );

    ASSERT_EQ(schedule1.size(), workload.size());
    ASSERT_EQ(schedule1.size(), schedule2.size());

    for (std::size_t i = 0; i < schedule1.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(schedule1[i].coreId, schedule2[i].coreId);

        EXPECT_EQ(
            schedule1[i].operation,
            schedule2[i].operation
        );

        EXPECT_EQ(schedule1[i].address, schedule2[i].address);

        EXPECT_EQ(schedule1[i].value, schedule2[i].value);
    }
}
TEST(ExecutionSchedulerTest, DifferentSeedsProduceDifferentSchedules) {

    ExecutionScheduler scheduler1(42);
    ExecutionScheduler scheduler2(99);

    std::vector<MemoryOperation> workload;

    for (std::size_t i = 0; i < 1000; ++i) {

        workload.push_back({
            i % 4,
            Operation::Write,
            100,
            static_cast<int>(i)
        });
    }

    auto schedule1 = scheduler1.schedule(
        workload,
        4,
        SchedulingPolicy::Random
    );

    auto schedule2 = scheduler2.schedule(
        workload,
        4,
        SchedulingPolicy::Random
    );

    ASSERT_EQ(schedule1.size(), workload.size());
    ASSERT_EQ(schedule1.size(), schedule2.size());

    bool different = false;

    for (std::size_t i = 0; i < schedule1.size(); ++i) {

        if (schedule1[i].value != schedule2[i].value) {

            different = true;
            break;
        }
    }

    EXPECT_TRUE(different);
}

TEST(ExecutionSchedulerTest, RandomPreservesPerCoreOrder) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload;

    for (std::size_t i = 0; i < 1000; ++i) {

        workload.push_back({
            i % 4,
            Operation::Write,
            100,
            static_cast<int>(i)
        });
    }

    auto scheduled = scheduler.schedule(
        workload,
        4,
        SchedulingPolicy::Random
    );

    ASSERT_EQ(scheduled.size(), workload.size());

    std::vector<int> nextExpectedValue = {
        0, 1, 2, 3
    };

    for (const auto& operation : scheduled) {

        ASSERT_LT(operation.coreId, 4);

        EXPECT_EQ(
            operation.value,
            nextExpectedValue[operation.coreId]
        );

        nextExpectedValue[operation.coreId] += 4;
    }

    EXPECT_EQ(nextExpectedValue[0], 1000);
    EXPECT_EQ(nextExpectedValue[1], 1001);
    EXPECT_EQ(nextExpectedValue[2], 1002);
    EXPECT_EQ(nextExpectedValue[3], 1003);
}
TEST(ExecutionSchedulerTest, RoundRobinHandlesUnevenWorkload) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload = {
        {0, Operation::Write, 100, 10},
        {0, Operation::Write, 100, 20},
        {0, Operation::Write, 100, 30},
        {1, Operation::Write, 100, 40},
        {3, Operation::Write, 100, 50},
        {3, Operation::Write, 100, 60}
    };

    auto scheduled = scheduler.schedule(
        workload,
        4,
        SchedulingPolicy::RoundRobin
    );

    ASSERT_EQ(scheduled.size(), 6);

    std::vector<std::size_t> expectedCores = {
        0, 1, 3, 0, 3, 0
    };

    std::vector<int> expectedValues = {
        10, 40, 50, 20, 60, 30
    };

    for (std::size_t i = 0; i < scheduled.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(scheduled[i].coreId, expectedCores[i]);

        EXPECT_EQ(scheduled[i].value, expectedValues[i]);

        EXPECT_EQ(scheduled[i].operation, Operation::Write);

        EXPECT_EQ(scheduled[i].address, 100);
    }
}

TEST(ExecutionSchedulerTest, RandomHandlesSingleActiveCore) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload = {
        {2, Operation::Write, 100, 10},
        {2, Operation::Read, 100, 0},
        {2, Operation::Write, 200, 20}
    };

    auto scheduled = scheduler.schedule(
        workload,
        4,
        SchedulingPolicy::Random
    );

    ASSERT_EQ(scheduled.size(), workload.size());

    for (std::size_t i = 0; i < scheduled.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(scheduled[i].coreId, 2);

        EXPECT_EQ(scheduled[i].value, workload[i].value);

        EXPECT_EQ(scheduled[i].address, workload[i].address);

        EXPECT_EQ(
            scheduled[i].operation,
            workload[i].operation
        );
    }
}
TEST(ExecutionSchedulerTest, RejectsZeroCores) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload;

    EXPECT_THROW(
        scheduler.schedule(
            workload,
            0,
            SchedulingPolicy::Sequential
        ),
        std::invalid_argument
    );
}

TEST(ExecutionSchedulerTest, RejectsInvalidCoreId) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload = {
        {4, Operation::Write, 100, 50}
    };

    for (auto policy : {
        SchedulingPolicy::Sequential,
        SchedulingPolicy::RoundRobin,
        SchedulingPolicy::Random
    }) {

        EXPECT_THROW(
            scheduler.schedule(workload, 4, policy),
            std::out_of_range
        );
    }
}

TEST(ExecutionSchedulerTest, HandlesEmptyWorkload) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload;

    for (auto policy : {
        SchedulingPolicy::Sequential,
        SchedulingPolicy::RoundRobin,
        SchedulingPolicy::Random
    }) {

        auto scheduled = scheduler.schedule(
            workload,
            4,
            policy
        );

        EXPECT_TRUE(scheduled.empty());
    }
}

TEST(ExecutionSchedulerTest, RejectsUnsupportedPolicy) {

    ExecutionScheduler scheduler(42);

    std::vector<MemoryOperation> workload = {
        {0, Operation::Read, 100, 0}
    };

    EXPECT_THROW(
        scheduler.schedule(
            workload,
            4,
            static_cast<SchedulingPolicy>(99)
        ),
        std::invalid_argument
    );
}

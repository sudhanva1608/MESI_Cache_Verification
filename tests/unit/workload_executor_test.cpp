#include <gtest/gtest.h>
#include "../../src/simulator/workload_executor.h"

TEST(WorkloadExecutorTest, ExecutesSingleRead) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);

    MemoryOperation operation = {
        0, Operation::Read, 100
    };

    executor.execute(operation);

    const auto* line =
        manager.getCache(0).findLine(100);

    ASSERT_NE(line, nullptr);

    EXPECT_EQ(line->state, MESIState::Exclusive);
    EXPECT_EQ(line->data, 0);
}

TEST(WorkloadExecutorTest, ExecutesSingleWrite) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);

    MemoryOperation operation = {
        0, Operation::Write, 100, 500
    };

    executor.execute(operation);

    const auto* line =
        manager.getCache(0).findLine(100);

    ASSERT_NE(line, nullptr);

    EXPECT_EQ(line->state, MESIState::Modified);
    EXPECT_EQ(line->data, 500);
}

TEST(WorkloadExecutorTest, ExecutesMultipleOperations) {

    CoherenceManager manager(3);
    WorkloadExecutor executor(manager);

    std::vector<MemoryOperation> workload = {
        {0, Operation::Read, 100},
        {1, Operation::Write, 100, 500},
        {2, Operation::Read, 100}
    };

    executor.executeWorkload(workload);

    const auto* line0 =
        manager.getCache(0).findLine(100);

    const auto* line1 =
        manager.getCache(1).findLine(100);

    const auto* line2 =
        manager.getCache(2).findLine(100);

    ASSERT_NE(line0, nullptr);
    ASSERT_NE(line1, nullptr);
    ASSERT_NE(line2, nullptr);

    EXPECT_EQ(line0->state, MESIState::Invalid);
    EXPECT_EQ(line1->state, MESIState::Shared);
    EXPECT_EQ(line2->state, MESIState::Shared);

    EXPECT_EQ(line1->data, 500);
    EXPECT_EQ(line2->data, 500);

    EXPECT_EQ(manager.readMemory(100), 500);
}
TEST(WorkloadExecutorTest, RecordsAllOperations) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);

    std::vector<MemoryOperation> workload = {
        {0, Operation::Read, 100},
        {1, Operation::Write, 100, 500},
        {0, Operation::Read, 100}
    };

    executor.executeWorkload(workload);

    const auto& history =
        executor.getOperationHistory();

    EXPECT_EQ(history.size(), 3);
}
TEST(WorkloadExecutorTest, RecordsSequentialNumbers) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);

    executor.execute({0, Operation::Read, 100});
    executor.execute({1, Operation::Write, 100, 500});
    executor.execute({0, Operation::Read, 100});

    const auto& history =
        executor.getOperationHistory();

    ASSERT_EQ(history.size(), 3);

    EXPECT_EQ(history[0].sequenceNumber, 1);
    EXPECT_EQ(history[1].sequenceNumber, 2);
    EXPECT_EQ(history[2].sequenceNumber, 3);
}
TEST(WorkloadExecutorTest, RecordsReadResults) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);

    executor.execute({0, Operation::Write, 100, 500});
    executor.execute({1, Operation::Read, 100});

    const auto& history =
        executor.getOperationHistory();

    ASSERT_EQ(history.size(), 2);

    EXPECT_FALSE(history[0].readResult.has_value());

    ASSERT_TRUE(history[1].readResult.has_value());
    EXPECT_EQ(history[1].readResult.value(), 500);
}
TEST(WorkloadExecutorTest, RecordsCacheHitOperations) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);

    executor.execute({0, Operation::Read, 100});
    executor.execute({0, Operation::Read, 100});

    const auto& history =
        executor.getOperationHistory();

    ASSERT_EQ(history.size(), 2);

    EXPECT_EQ(history[0].busTransactionsBefore, 0);
    EXPECT_EQ(history[0].busTransactionsAfter, 1);

    EXPECT_EQ(history[1].busTransactionsBefore, 1);
    EXPECT_EQ(history[1].busTransactionsAfter, 1);
}
TEST(WorkloadExecutorTest, RecordsOperationDetails) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);

    executor.execute({1, Operation::Write, 200, 800});

    const auto& history =
        executor.getOperationHistory();

    ASSERT_EQ(history.size(), 1);

    EXPECT_EQ(history[0].operation.coreId, 1);
    EXPECT_EQ(history[0].operation.operation,
              Operation::Write);
    EXPECT_EQ(history[0].operation.address, 200);
    EXPECT_EQ(history[0].operation.value, 800);
}

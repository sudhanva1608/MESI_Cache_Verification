#include <gtest/gtest.h>
#include "../../src/simulator/workload_generator.h"
#include "../../src/verification/verified_executor.h"
#include "../../src/simulator/execution_scheduler.h"
#include <stdexcept>
TEST(VerifiedExecutorTest, VerifiesSingleRead) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.execute({
        0, Operation::Read, 100, 0
    });

    const auto& history =
        executor.getVerificationHistory();

    ASSERT_EQ(history.size(), 1u);
    EXPECT_TRUE(history[0].passed());
    EXPECT_FALSE(executor.hasViolations());
}

TEST(VerifiedExecutorTest, VerifiesSingleWrite) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.execute({
        0, Operation::Write, 100, 50
    });

    const auto& history =
        executor.getVerificationHistory();

    ASSERT_EQ(history.size(), 1u);
    EXPECT_TRUE(history[0].passed());
    EXPECT_EQ(executor.getViolationCount(), 0u);
}

TEST(VerifiedExecutorTest, VerifiesMultipleOperations) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.executeWorkload({
        {0, Operation::Write, 100, 50},
        {1, Operation::Read, 100, 0},
        {1, Operation::Write, 100, 80},
        {0, Operation::Read, 100, 0}
    });

    const auto& history =
        executor.getVerificationHistory();

    ASSERT_EQ(history.size(), 4u);

    for (const auto& record : history) {
        EXPECT_TRUE(record.passed());
    }

    EXPECT_FALSE(executor.hasViolations());
}

TEST(VerifiedExecutorTest, RecordsSequentialNumbers) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.executeWorkload({
        {0, Operation::Read, 100, 0},
        {1, Operation::Write, 100, 50},
        {0, Operation::Read, 100, 0}
    });

    const auto& history =
        executor.getVerificationHistory();

    ASSERT_EQ(history.size(), 3u);

    EXPECT_EQ(history[0].sequenceNumber, 1u);
    EXPECT_EQ(history[1].sequenceNumber, 2u);
    EXPECT_EQ(history[2].sequenceNumber, 3u);
}

TEST(VerifiedExecutorTest, MatchesOperationHistory) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.executeWorkload({
        {0, Operation::Write, 100, 50},
        {1, Operation::Read, 100, 0}
    });

    const auto& operations =
        executor.getOperationHistory();

    const auto& verifications =
        executor.getVerificationHistory();

    ASSERT_EQ(operations.size(), 2u);
    ASSERT_EQ(operations.size(), verifications.size());

    for (std::size_t i = 0; i < operations.size(); ++i) {

        EXPECT_EQ(
            operations[i].sequenceNumber,
            verifications[i].sequenceNumber
        );

        EXPECT_EQ(
            operations[i].operation.address,
            verifications[i].operation.address
        );

        EXPECT_EQ(
            operations[i].operation.coreId,
            verifications[i].operation.coreId
        );
    }
}
TEST(VerifiedExecutorTest, VerifiesLargeRandomWorkload) {

    CoherenceManager manager(8);

    VerifiedExecutor executor(manager, 8);

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        8,
        10000,
        {100, 200, 300, 400, 500},
        WorkloadPattern::Random
    );

    executor.executeWorkload(workload);

    const auto& history =
        executor.getVerificationHistory();

    ASSERT_EQ(history.size(), 10000u);

    EXPECT_EQ(
        executor.getOperationHistory().size(),
        10000u
    );

    EXPECT_EQ(executor.getViolationCount(), 0u);

    EXPECT_FALSE(executor.hasViolations());

    for (const auto& record : history) {
        ASSERT_TRUE(record.passed())
            << "Violation at operation "
            << record.sequenceNumber;
    }
}
TEST(VerifiedExecutorTest, VerifiesAllSchedulingPolicies) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        8,
        10000,
        {100, 200, 300, 400, 500},
        WorkloadPattern::Random
    );

    for (auto policy : {
        SchedulingPolicy::Sequential,
        SchedulingPolicy::RoundRobin,
        SchedulingPolicy::Random
    }) {

        CoherenceManager manager(8);

        ExecutionScheduler scheduler(42);

        VerifiedExecutor executor(manager, 8);

        auto scheduledWorkload = scheduler.schedule(
            workload,
            8,
            policy
        );

        executor.executeWorkload(scheduledWorkload);

        ASSERT_EQ(
            executor.getVerificationHistory().size(),
            10000u
        );

        EXPECT_EQ(executor.getViolationCount(), 0u);

        EXPECT_FALSE(executor.hasViolations());
    }
}
TEST(VerifiedExecutorTest, AcceptsCorrectCoreCount) {

    CoherenceManager manager(4);

    EXPECT_NO_THROW(
        VerifiedExecutor executor(manager, 4)
    );
}

TEST(VerifiedExecutorTest, RejectsZeroCores) {

    CoherenceManager manager(4);

    EXPECT_THROW(
        VerifiedExecutor executor(manager, 0),
        std::invalid_argument
    );
}

TEST(VerifiedExecutorTest, RejectsInsufficientCoreCount) {

    CoherenceManager manager(4);

    EXPECT_THROW(
        VerifiedExecutor executor(manager, 2),
        std::invalid_argument
    );
}

TEST(VerifiedExecutorTest, RejectsExcessiveCoreCount) {

    CoherenceManager manager(4);

    EXPECT_THROW(
        VerifiedExecutor executor(manager, 8),
        std::out_of_range
    );
}

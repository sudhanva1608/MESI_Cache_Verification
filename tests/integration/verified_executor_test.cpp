#include <gtest/gtest.h>
#include "../../src/simulator/workload_generator.h"
#include "../../src/verification/verified_executor.h"
#include "../../src/simulator/execution_scheduler.h"
#include "../../src/coverage/coverage_reporter.h"

#include <iostream>
#include <stdexcept>
// Verifies successful single read execution.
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

// Verifies successful single write execution.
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

// Multiple operations retain valid verification.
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

// Sequence numbers track operations in order.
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

// Verification history matches operation history.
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
// Large random workloads verify successfully.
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
// Scheduling policies preserve verification results.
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
// Matching core count is accepted.
TEST(VerifiedExecutorTest, AcceptsCorrectCoreCount) {

    CoherenceManager manager(4);

    EXPECT_NO_THROW(
        VerifiedExecutor executor(manager, 4)
    );
}

// Zero core count is rejected.
TEST(VerifiedExecutorTest, RejectsZeroCores) {

    CoherenceManager manager(4);

    EXPECT_THROW(
        VerifiedExecutor executor(manager, 0),
        std::invalid_argument
    );
}

// Insufficient core count is rejected.
TEST(VerifiedExecutorTest, RejectsInsufficientCoreCount) {

    CoherenceManager manager(4);

    EXPECT_THROW(
        VerifiedExecutor executor(manager, 2),
        std::invalid_argument
    );
}

// Excessive core count is rejected.
TEST(VerifiedExecutorTest, RejectsExcessiveCoreCount) {

    CoherenceManager manager(4);

    EXPECT_THROW(
        VerifiedExecutor executor(manager, 8),
        std::out_of_range
    );
}

// Coverage collection is disabled by default.
TEST(VerifiedExecutorTest, CoverageDisabledByDefault) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.execute({
        0, Operation::Read, 100, 0
    });

    const auto& metrics = executor.getCoverageMetrics();

    EXPECT_EQ(metrics.totalOperations, 0u);
    EXPECT_TRUE(metrics.operationHits.empty());
    EXPECT_TRUE(metrics.stateHits.empty());
    EXPECT_TRUE(metrics.actionHits.empty());
    EXPECT_TRUE(metrics.requesterTransitionHits.empty());
    EXPECT_TRUE(metrics.remoteTransitionHits.empty());
    EXPECT_TRUE(metrics.crossCoverageHits.empty());
}

// MESI execution records functional coverage.
TEST(VerifiedExecutorTest, CollectsCoverageFromMESIExecution) {

    CoherenceManager manager(2);

    VerifiedExecutor executor(
        manager,
        2,
        0,
        VerificationScope::AccessedAddress,
        true
    );

    executor.executeWorkload({
        {0, Operation::Read, 100, 0},
        {1, Operation::Read, 100, 0},
        {0, Operation::Write, 100, 50},
        {0, Operation::Read, 100, 0},
        {0, Operation::Write, 100, 80},
        {1, Operation::Write, 100, 100}
    });

    const auto& metrics = executor.getCoverageMetrics();

    EXPECT_EQ(metrics.totalOperations, 6u);

    // C01: Read and Write.
    EXPECT_EQ(metrics.operationHits.at(Operation::Read), 3u);
    EXPECT_EQ(metrics.operationHits.at(Operation::Write), 3u);

    // C02: Two requester-state observations per operation.
    std::size_t totalStateHits = 0;
    for (const auto& entry : metrics.stateHits) {
        totalStateHits += entry.second;
    }
    EXPECT_EQ(totalStateHits, 12u);

    // C03: Six requester transitions observed.
    EXPECT_EQ(metrics.requesterTransitionHits.size(), 6u);

    // C04: None, BusRd, BusRdX and BusUpgr.
    EXPECT_EQ(executor.getCoverageMetrics().actionHits.size(), 4u);

    // C05: Three actual remote state transitions.
    EXPECT_EQ(metrics.totalRemoteTransitions, 3u);

    // C06: Six operation/action/transition combinations.
    EXPECT_EQ(metrics.crossCoverageHits.size(), 6u);

    // Every operation should have an unambiguous action observation.
    EXPECT_EQ(metrics.invalidActionObservations, 0u);

    EXPECT_FALSE(executor.hasViolations());
}

//Full Coverage stimulus
TEST(VerifiedExecutorTest, ExercisesAllExpectedCoverageBins) {

    CoherenceManager manager(2);

    VerifiedExecutor executor(
        manager,
        2,
        0,
        VerificationScope::AccessedAddress,
        true
    );

    executor.executeWorkload({

        // I -> E, E -> E
        {0, Operation::Read, 100, 0},
        {0, Operation::Read, 101, 0},
        {0, Operation::Read, 101, 0},

        // E -> M
        {0, Operation::Read, 102, 0},
        {0, Operation::Write, 102, 10},

        // I -> M, M -> M (Read)
        {0, Operation::Write, 103, 20},
        {0, Operation::Read, 103, 0},

        // M -> M (Write)
        {0, Operation::Write, 104, 30},
        {0, Operation::Write, 104, 40},

        // I -> S, S -> S; remote E -> S
        {0, Operation::Read, 105, 0},
        {1, Operation::Read, 105, 0},
        {1, Operation::Read, 105, 0},

        // I -> S, S -> M; remote S -> I
        {0, Operation::Read, 106, 0},
        {1, Operation::Read, 106, 0},
        {1, Operation::Write, 106, 50},

        // Another I -> S
        {0, Operation::Read, 107, 0},
        {1, Operation::Read, 107, 0},

        // I -> M
        {0, Operation::Write, 108, 60},

        // Remote M -> S
        {0, Operation::Write, 109, 70},
        {1, Operation::Read, 109, 0},

        // Remote E -> S
        {0, Operation::Read, 110, 0},
        {1, Operation::Read, 110, 0},

        // Remote M -> I
        {0, Operation::Write, 111, 80},
        {1, Operation::Write, 111, 90},

        // Remote E -> I
        {0, Operation::Read, 112, 0},
        {1, Operation::Write, 112, 100},

        // Remote S -> I
        {0, Operation::Read, 113, 0},
        {1, Operation::Read, 113, 0},
        {0, Operation::Write, 113, 110}
    });
    printCoverageReport(
        executor.getCoverageMetrics(),
        std::cout
    );
    

    const auto& metrics = executor.getCoverageMetrics();

    // C01: Read and Write.
    EXPECT_EQ(
        CoverageMetrics::coveragePercent(
            metrics.operationHits.size(), 2
        ),
        100.0
    );

    // C02: All four requester states.
    EXPECT_EQ(
        CoverageMetrics::coveragePercent(
            metrics.stateHits.size(), 4
        ),
        100.0
    );

    // C03: All nine requester transitions.
    EXPECT_EQ(
        executor.getCoverageMetrics().requesterTransitionHits.size(),
        CoverageCollector::getExpectedRequesterTransitions().size()
    );

    // C04: All four coherence actions.
    EXPECT_EQ(metrics.actionHits.size(), 4u);

    // C05: All five remote transitions.
    EXPECT_EQ(
        executor.getCoverageMetrics().remoteTransitionHits.size(),
        CoverageCollector::getExpectedRemoteTransitions().size()
    );

    // C06: All nine requester cross-coverage bins.
    EXPECT_EQ(
        metrics.crossCoverageHits.size(),
        CoverageCollector::getExpectedCrossTransitions().size()
    );

    EXPECT_EQ(metrics.totalOperations, 29u);

    // Verify exact requester transition membership.
    for (const auto& expected :
         CoverageCollector::getExpectedRequesterTransitions()) {

        EXPECT_TRUE(
            metrics.requesterTransitionHits.count(expected) > 0
        );
    }

    // Verify exact remote transition membership.
    for (const auto& expected :
         CoverageCollector::getExpectedRemoteTransitions()) {

        EXPECT_TRUE(
            metrics.remoteTransitionHits.count(expected) > 0
        );
    }

    // Verify exact cross-coverage membership.
    for (const auto& expected :
         CoverageCollector::getExpectedCrossTransitions()) {

        EXPECT_TRUE(
            metrics.crossCoverageHits.count(expected) > 0
        );
    }

    EXPECT_EQ(metrics.invalidActionObservations, 0u);

    EXPECT_EQ(metrics.unexpectedRequesterTransitions, 0u);
    EXPECT_EQ(metrics.unexpectedRemoteTransitions, 0u);
    EXPECT_EQ(metrics.unexpectedCrossTransitions, 0u);

    EXPECT_FALSE(executor.hasViolations());
}
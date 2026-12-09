#include <gtest/gtest.h>

#include "../../src/experiments/verification_overhead_runner.h"

#include <cmath>

TEST(VerificationOverheadRunnerTest, ExecutesAllThreeModes) {

    ExperimentConfiguration config;
    config.coreCount = 4;
    config.operationCount = 1000;

    auto result = VerificationOverheadRunner::run(config);

    EXPECT_EQ(result.baseline.totalOperations, 1000);
    EXPECT_EQ(result.accessedAddress.totalOperations, 1000);
    EXPECT_EQ(result.allTrackedAddresses.totalOperations, 1000);
}

TEST(VerificationOverheadRunnerTest, RecordsExecutionTime) {

    ExperimentConfiguration config;
    config.operationCount = 1000;

    auto result = VerificationOverheadRunner::run(config);

    EXPECT_GT(result.baseline.executionTimeMs, 0.0);
    EXPECT_GT(result.accessedAddress.executionTimeMs, 0.0);
    EXPECT_GT(result.allTrackedAddresses.executionTimeMs, 0.0);
}

TEST(VerificationOverheadRunnerTest, ReportsZeroViolations) {

    ExperimentConfiguration config;
    config.operationCount = 1000;

    auto result = VerificationOverheadRunner::run(config);

    EXPECT_EQ(result.accessedAddress.totalViolations, 0);
    EXPECT_EQ(result.allTrackedAddresses.totalViolations, 0);
}

TEST(VerificationOverheadRunnerTest, CalculatesThroughput) {

    ExecutionTimingMetrics metrics;

    metrics.totalOperations = 10000;
    metrics.executionTimeMs = 200.0;

    EXPECT_DOUBLE_EQ(metrics.throughput(), 50000.0);
}

TEST(VerificationOverheadRunnerTest, HandlesZeroExecutionTime) {

    ExecutionTimingMetrics metrics;

    metrics.totalOperations = 1000;
    metrics.executionTimeMs = 0.0;

    EXPECT_DOUBLE_EQ(metrics.throughput(), 0.0);
}

TEST(VerificationOverheadRunnerTest, HandlesEmptyWorkload) {

    ExperimentConfiguration config;
    config.operationCount = 0;

    auto result = VerificationOverheadRunner::run(config);

    EXPECT_EQ(result.baseline.totalOperations, 0);
    EXPECT_EQ(result.accessedAddress.totalOperations, 0);
    EXPECT_EQ(result.allTrackedAddresses.totalOperations, 0);

    EXPECT_DOUBLE_EQ(result.baseline.throughput(), 0.0);
    EXPECT_DOUBLE_EQ(result.accessedAddress.throughput(), 0.0);
    EXPECT_DOUBLE_EQ(result.allTrackedAddresses.throughput(), 0.0);
}

TEST(VerificationOverheadRunnerTest, ReportsFiniteThroughput) {

    ExperimentConfiguration config;
    config.operationCount = 1000;

    auto result = VerificationOverheadRunner::run(config);

    EXPECT_TRUE(std::isfinite(result.baseline.throughput()));
    EXPECT_TRUE(std::isfinite(result.accessedAddress.throughput()));
    EXPECT_TRUE(std::isfinite(result.allTrackedAddresses.throughput()));
}
TEST(VerificationOverheadRunnerTest, SupportsAllExecutionOrders) {

    ExperimentConfiguration config;
    config.coreCount = 4;
    config.operationCount = 1000;

    for (std::size_t repetition = 0; repetition < 6; ++repetition) {

        SCOPED_TRACE(repetition);

        auto result =
            VerificationOverheadRunner::run(config, repetition);

        EXPECT_EQ(result.baseline.totalOperations, 1000);
        EXPECT_EQ(result.accessedAddress.totalOperations, 1000);
        EXPECT_EQ(result.allTrackedAddresses.totalOperations, 1000);

        EXPECT_GT(result.baseline.executionTimeMs, 0.0);
        EXPECT_GT(result.accessedAddress.executionTimeMs, 0.0);
        EXPECT_GT(result.allTrackedAddresses.executionTimeMs, 0.0);

        EXPECT_EQ(result.accessedAddress.totalViolations, 0);
        EXPECT_EQ(result.allTrackedAddresses.totalViolations, 0);
    }
}

TEST(VerificationOverheadRunnerTest, SupportsRepeatedOrderCycles) {

    ExperimentConfiguration config;
    config.operationCount = 1000;

    auto result =
        VerificationOverheadRunner::run(config, 12);

    EXPECT_EQ(result.baseline.totalOperations, 1000);
    EXPECT_EQ(result.accessedAddress.totalOperations, 1000);
    EXPECT_EQ(result.allTrackedAddresses.totalOperations, 1000);

    EXPECT_EQ(result.accessedAddress.totalViolations, 0);
    EXPECT_EQ(result.allTrackedAddresses.totalViolations, 0);
}

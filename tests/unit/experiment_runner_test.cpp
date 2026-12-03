#include <gtest/gtest.h>
#include <stdexcept>
#include "../../src/experiments/experiment_runner.h"

TEST(ExperimentRunnerTest, ExecutesConfiguredWorkload) {

    ExperimentConfiguration config;

    config.experimentId = "EXP001";
    config.coreCount = 4;
    config.operationCount = 1000;

    ExperimentMetrics metrics =
        ExperimentRunner::run(config);

    EXPECT_EQ(metrics.coreCount, 4);

    EXPECT_EQ(
        metrics.cacheStatistics.totalAccesses(),
        1000
    );

    EXPECT_EQ(
        metrics.perCoreStatistics.size(),
        4
    );
}
TEST(ExperimentRunnerTest, ReproducesResultsWithSameSeeds) {

    ExperimentConfiguration config;

    config.coreCount = 4;
    config.operationCount = 10000;

    config.workloadSeed = 42;
    config.schedulingSeed = 43;

    config.schedulingPolicy =
        SchedulingPolicy::Random;

    ExperimentMetrics first =
        ExperimentRunner::run(config);

    ExperimentMetrics second =
        ExperimentRunner::run(config);

    EXPECT_EQ(
        first.cacheStatistics.readHits,
        second.cacheStatistics.readHits
    );

    EXPECT_EQ(
        first.cacheStatistics.readMisses,
        second.cacheStatistics.readMisses
    );

    EXPECT_EQ(
        first.cacheStatistics.writeHits,
        second.cacheStatistics.writeHits
    );

    EXPECT_EQ(
        first.cacheStatistics.writeMisses,
        second.cacheStatistics.writeMisses
    );

    EXPECT_EQ(
        first.coherenceStatistics.totalBusTransactions(),
        second.coherenceStatistics.totalBusTransactions()
    );

    EXPECT_EQ(
        first.coherenceStatistics.invalidationCount,
        second.coherenceStatistics.invalidationCount
    );

    EXPECT_EQ(
        first.coherenceStatistics.writebackCount,
        second.coherenceStatistics.writebackCount
    );
}
TEST(ExperimentRunnerTest, HandlesPrivateAddressWorkload) {

    ExperimentConfiguration config;

    config.coreCount = 4;
    config.operationCount = 10000;

    config.addresses = {
        100, 200, 300, 400
    };

    config.workload =
        WorkloadPattern::PrivateAddress;

    ExperimentMetrics metrics =
        ExperimentRunner::run(config);

    EXPECT_EQ(
        metrics.cacheStatistics.totalAccesses(),
        10000
    );

    EXPECT_EQ(
        metrics.cacheStatistics.totalHits(),
        9996
    );

    EXPECT_EQ(
        metrics.cacheStatistics.totalMisses(),
        4
    );

    EXPECT_EQ(
        metrics.coherenceStatistics.totalBusTransactions(),
        4
    );

    EXPECT_EQ(
        metrics.coherenceStatistics.invalidationCount,
        0
    );

    EXPECT_DOUBLE_EQ(
        metrics.busTransactionsPerAccess(),
        0.0004
    );
}
TEST(ExperimentRunnerTest, HandlesPingPongWorkload) {

    ExperimentConfiguration config;

    config.coreCount = 2;
    config.operationCount = 10000;

    config.addresses = {100};

    config.workload =
        WorkloadPattern::PingPong;

    config.schedulingPolicy =
        SchedulingPolicy::Sequential;

    ExperimentMetrics metrics =
        ExperimentRunner::run(config);

    EXPECT_EQ(
        metrics.cacheStatistics.totalAccesses(),
        10000
    );

    EXPECT_EQ(
        metrics.cacheStatistics.totalHits(),
        0
    );

    EXPECT_EQ(
        metrics.cacheStatistics.totalMisses(),
        10000
    );

    EXPECT_EQ(
        metrics.coherenceStatistics.busRdXCount,
        10000
    );

    EXPECT_EQ(
        metrics.coherenceStatistics.invalidationCount,
        9999
    );

    EXPECT_DOUBLE_EQ(
        metrics.busTransactionsPerAccess(),
        1.0
    );
}
TEST(ExperimentRunnerTest, KeepsExperimentsIndependent) {

    ExperimentConfiguration config;

    config.coreCount = 2;
    config.addresses = {100};
    config.operationCount = 10000;

    config.workload = WorkloadPattern::PingPong;

    ExperimentMetrics first =
        ExperimentRunner::run(config);

    config.operationCount = 100;

    ExperimentMetrics second =
        ExperimentRunner::run(config);

    EXPECT_EQ(
        first.cacheStatistics.totalAccesses(),
        10000
    );

    EXPECT_EQ(
        second.cacheStatistics.totalAccesses(),
        100
    );

    EXPECT_EQ(
        second.coherenceStatistics.totalBusTransactions(),
        100
    );

    EXPECT_EQ(
        second.coherenceStatistics.invalidationCount,
        99
    );
}
TEST(ExperimentRunnerTest, RejectsZeroCores) {

    ExperimentConfiguration config;

    config.coreCount = 0;

    EXPECT_THROW(
        ExperimentRunner::run(config),
        std::invalid_argument
    );
}

TEST(ExperimentRunnerTest, RejectsEmptyAddresses) {

    ExperimentConfiguration config;

    config.addresses.clear();

    EXPECT_THROW(
        ExperimentRunner::run(config),
        std::invalid_argument
    );
}

TEST(ExperimentRunnerTest, RejectsInvalidPingPongConfiguration) {

    ExperimentConfiguration config;

    config.coreCount = 1;

    config.workload = WorkloadPattern::PingPong;

    EXPECT_THROW(
        ExperimentRunner::run(config),
        std::invalid_argument
    );
}

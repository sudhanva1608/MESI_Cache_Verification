#include <gtest/gtest.h>

#include "../../src/experiments/exploration_experiment_runner.h"

// TEST 1 - Verify experiment metrics for independent writes.
TEST(ExplorationExperimentRunnerTest, IndependentWrites) {
    ExplorationExperimentConfiguration config;

    config.experimentId = "independent_writes";
    config.coreCount = 2;

    config.workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 200, 800}
    };

    auto result = ExplorationExperimentRunner::run(config);
    const auto& metrics = result.metrics;

    EXPECT_EQ(metrics.exhaustiveOperations, 4);
    EXPECT_EQ(metrics.dfsOperations, 6);

    EXPECT_EQ(metrics.exhaustiveSchedules, 2);
    EXPECT_EQ(metrics.dfsStatesVisited, 5);
    EXPECT_EQ(metrics.dfsUniqueStates, 4);
    EXPECT_EQ(metrics.dfsDuplicateStates, 1);

    EXPECT_EQ(metrics.exhaustiveTerminalStates, 1);
    EXPECT_EQ(metrics.dfsTerminalStates, 1);

    EXPECT_EQ(metrics.exhaustiveFailedSchedules, 0);
    EXPECT_EQ(metrics.dfsFailedStates, 0);

    EXPECT_TRUE(metrics.completeComparison());
    EXPECT_TRUE(metrics.terminalStatesEquivalent);

    EXPECT_DOUBLE_EQ(
        metrics.operationReductionPercent(), -50.0
    );

    EXPECT_DOUBLE_EQ(
        metrics.duplicateRatePercent(), 20.0
    );

    EXPECT_GE(metrics.exhaustiveTimeMs, 0.0);
    EXPECT_GE(metrics.dfsTimeMs, 0.0);
}

// TEST 2 - Verify preservation of conflicting terminal states.
TEST(ExplorationExperimentRunnerTest, ConflictingWrites) {
    ExplorationExperimentConfiguration config;

    config.experimentId = "conflicting_writes";

    config.workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 100, 800}
    };

    auto result = ExplorationExperimentRunner::run(config);
    const auto& metrics = result.metrics;

    EXPECT_EQ(metrics.exhaustiveTerminalStates, 2);
    EXPECT_EQ(metrics.dfsTerminalStates, 2);
    EXPECT_EQ(metrics.dfsDuplicateStates, 0);

    EXPECT_TRUE(metrics.completeComparison());
    EXPECT_TRUE(metrics.terminalStatesEquivalent);
}

// TEST 3 - Verify operation reduction for independent workloads.
TEST(ExplorationExperimentRunnerTest, OperationReduction) {
    ExplorationExperimentConfiguration config;

    config.experimentId = "independent_four";

    for (std::size_t coreId = 0; coreId < 2; ++coreId) {

        for (int i = 0; i < 4; ++i) {

            config.workload.push_back({
                coreId,
                Operation::Write,
                100 + static_cast<int>(coreId),
                i + 1
            });
        }
    }

    auto result = ExplorationExperimentRunner::run(config);
    const auto& metrics = result.metrics;

    EXPECT_EQ(metrics.exhaustiveOperations, 560);
    EXPECT_EQ(metrics.dfsOperations, 180);

    EXPECT_NEAR(
        metrics.operationReductionPercent(),
        67.857142857,
        0.000001
    );

    EXPECT_TRUE(metrics.completeComparison());
    EXPECT_TRUE(metrics.terminalStatesEquivalent);
}

// TEST 4 - Verify incomplete comparison after exhaustive truncation.
TEST(ExplorationExperimentRunnerTest, ExhaustiveTruncation) {
    ExplorationExperimentConfiguration config;

    config.maxSchedules = 1;

    config.workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 200, 800}
    };

    auto result = ExplorationExperimentRunner::run(config);
    const auto& metrics = result.metrics;

    EXPECT_TRUE(metrics.exhaustiveTruncated);
    EXPECT_FALSE(metrics.dfsTruncated);

    EXPECT_FALSE(metrics.completeComparison());
    EXPECT_FALSE(metrics.terminalStatesEquivalent);
}

// TEST 5 - Verify incomplete comparison after DFS truncation.
TEST(ExplorationExperimentRunnerTest, DFSTruncation) {
    ExplorationExperimentConfiguration config;

    config.maxStates = 3;

    config.workload = {
        {0, Operation::Write, 100, 500},
        {1, Operation::Write, 200, 800}
    };

    auto result = ExplorationExperimentRunner::run(config);
    const auto& metrics = result.metrics;

    EXPECT_FALSE(metrics.exhaustiveTruncated);
    EXPECT_TRUE(metrics.dfsTruncated);

    EXPECT_FALSE(metrics.completeComparison());
    EXPECT_FALSE(metrics.terminalStatesEquivalent);
}

// TEST 6 - Verify experiment handling of an empty workload.
TEST(ExplorationExperimentRunnerTest, EmptyWorkload) {
    ExplorationExperimentConfiguration config;

    auto result = ExplorationExperimentRunner::run(config);
    const auto& metrics = result.metrics;

    EXPECT_EQ(metrics.exhaustiveOperations, 0);
    EXPECT_EQ(metrics.dfsOperations, 0);

    EXPECT_EQ(metrics.exhaustiveTerminalStates, 1);
    EXPECT_EQ(metrics.dfsTerminalStates, 1);

    EXPECT_DOUBLE_EQ(
        metrics.operationReductionPercent(), 0.0
    );

    EXPECT_TRUE(metrics.completeComparison());
    EXPECT_TRUE(metrics.terminalStatesEquivalent);
}

// TEST 7 - Verify derived metrics using controlled numerical inputs.
TEST(ExplorationExperimentRunnerTest, DerivedMetrics) {
    ExplorationMetrics metrics;

    metrics.exhaustiveOperations = 100;
    metrics.dfsOperations = 25;

    metrics.exhaustiveTimeMs = 20.0;
    metrics.dfsTimeMs = 5.0;

    metrics.dfsStatesVisited = 100;
    metrics.dfsDuplicateStates = 40;

    EXPECT_DOUBLE_EQ(
        metrics.operationReductionPercent(), 75.0
    );

    EXPECT_DOUBLE_EQ(metrics.speedup(), 4.0);

    EXPECT_DOUBLE_EQ(
        metrics.duplicateRatePercent(), 40.0
    );
}

// TEST 8 - Verify safe handling of zero metric denominators.
TEST(ExplorationExperimentRunnerTest, ZeroDenominators) {
    ExplorationMetrics metrics;

    EXPECT_DOUBLE_EQ(
        metrics.operationReductionPercent(), 0.0
    );

    EXPECT_DOUBLE_EQ(metrics.speedup(), 0.0);

    EXPECT_DOUBLE_EQ(
        metrics.duplicateRatePercent(), 0.0
    );
}
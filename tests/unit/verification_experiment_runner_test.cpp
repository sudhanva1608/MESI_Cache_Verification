#include <gtest/gtest.h>

#include "../../src/experiments/experiment_runner.h"
#include "../../src/experiments/verification_experiment_runner.h"

TEST(VerificationExperimentRunnerTest, VerifiesConfiguredWorkload) {

  ExperimentConfiguration config;

  config.coreCount = 4;
  config.operationCount = 1000;
  config.addresses = {100, 200, 300, 400};

  auto result = VerificationExperimentRunner::run(config);

  const auto &metrics = result.verificationMetrics;

  EXPECT_EQ(metrics.totalOperations, 1000u);

  EXPECT_EQ(metrics.verifiedOperations, 1000u);

  EXPECT_EQ(metrics.passedOperations + metrics.failedOperations, 1000u);
}
TEST(VerificationExperimentRunnerTest, ReportsZeroViolations) {

  ExperimentConfiguration config;

  config.coreCount = 4;
  config.operationCount = 1000;
  config.addresses = {100, 200, 300, 400};

  auto result = VerificationExperimentRunner::run(config);

  const auto &metrics = result.verificationMetrics;

  EXPECT_EQ(metrics.passedOperations, 1000u);
  EXPECT_EQ(metrics.failedOperations, 0u);

  EXPECT_EQ(metrics.invariantViolations, 0u);
  EXPECT_EQ(metrics.dataViolations, 0u);
  EXPECT_EQ(metrics.transitionViolations, 0u);

  EXPECT_EQ(metrics.totalViolations(), 0u);
  EXPECT_DOUBLE_EQ(metrics.passRate(), 1.0);
}
TEST(VerificationExperimentRunnerTest, CalculatesPassRate) {

  VerificationMetrics metrics;

  metrics.totalOperations = 100;
  metrics.verifiedOperations = 100;
  metrics.passedOperations = 80;
  metrics.failedOperations = 20;

  EXPECT_DOUBLE_EQ(metrics.passRate(), 0.8);
}
TEST(VerificationExperimentRunnerTest, HandlesEmptyWorkload) {

  ExperimentConfiguration config;

  config.operationCount = 0;

  auto result = VerificationExperimentRunner::run(config);

  const auto &metrics = result.verificationMetrics;

  EXPECT_EQ(metrics.totalOperations, 0u);
  EXPECT_EQ(metrics.verifiedOperations, 0u);
  EXPECT_EQ(metrics.passedOperations, 0u);
  EXPECT_EQ(metrics.failedOperations, 0u);
  EXPECT_EQ(metrics.totalViolations(), 0u);

  EXPECT_DOUBLE_EQ(metrics.passRate(), 0.0);
}
TEST(VerificationExperimentRunnerTest, SupportsBothVerificationScopes) {

  ExperimentConfiguration config;

  config.coreCount = 4;
  config.operationCount = 1000;
  config.addresses = {100, 200, 300, 400};

  for (auto scope : {VerificationScope::AccessedAddress,
                     VerificationScope::AllTrackedAddresses}) {

    auto result = VerificationExperimentRunner::run(config, scope);

    const auto &metrics = result.verificationMetrics;

    EXPECT_EQ(metrics.verifiedOperations, 1000u);
    EXPECT_EQ(metrics.passedOperations, 1000u);
    EXPECT_EQ(metrics.failedOperations, 0u);
    EXPECT_EQ(metrics.totalViolations(), 0u);
    EXPECT_DOUBLE_EQ(metrics.passRate(), 1.0);
  }
}
TEST(VerificationExperimentRunnerTest, PreservesPerformanceMetrics) {

  ExperimentConfiguration config;

  config.coreCount = 4;
  config.operationCount = 1000;
  config.addresses = {100, 200, 300, 400};

  auto baseline = ExperimentRunner::run(config);

  auto verified = VerificationExperimentRunner::run(config);

  const auto &actual = verified.performanceMetrics;

  EXPECT_EQ(baseline.cacheStatistics.totalAccesses(),
            actual.cacheStatistics.totalAccesses());

  EXPECT_EQ(baseline.cacheStatistics.totalHits(),
            actual.cacheStatistics.totalHits());

  EXPECT_EQ(baseline.cacheStatistics.totalMisses(),
            actual.cacheStatistics.totalMisses());

  EXPECT_EQ(baseline.coherenceStatistics.totalBusTransactions(),
            actual.coherenceStatistics.totalBusTransactions());

  EXPECT_EQ(baseline.coherenceStatistics.invalidationCount,
            actual.coherenceStatistics.invalidationCount);

  EXPECT_EQ(baseline.coherenceStatistics.writebackCount,
            actual.coherenceStatistics.writebackCount);

  EXPECT_EQ(verified.verificationMetrics.totalViolations(), 0u);
}

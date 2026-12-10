#include <gtest/gtest.h>

#include "../../src/experiments/fault_campaign_runner.h"

namespace {

FaultCampaignConfiguration makeConfiguration(
    FaultType fault
) {
    FaultCampaignConfiguration config;

    config.experiment.coreCount = 2;
    config.experiment.operationCount = 100;
    config.experiment.addresses = {100, 200, 300, 400};

    config.experiment.workloadSeed = 42;
    config.experiment.schedulingSeed = 43;

    config.experiment.workload =
        WorkloadPattern::WriteIntensive;

    config.experiment.schedulingPolicy =
        SchedulingPolicy::Sequential;

    config.fault.type = fault;

    return config;
}

}

// TEST 1 - Verify a fault-disabled campaign produces no violations.
TEST(FaultCampaignRunnerTest, FaultDisabledCampaign) {

    auto config = makeConfiguration(FaultType::None);

    auto result = FaultCampaignRunner::run(config);

    const auto& metrics = result.metrics;

    EXPECT_EQ(metrics.totalOperations, 100);
    EXPECT_EQ(metrics.faultActivations, 0);
    EXPECT_EQ(metrics.activatingOperations, 0);
    EXPECT_EQ(metrics.failedOperations, 0);
    EXPECT_EQ(metrics.totalViolations(), 0);

    EXPECT_TRUE(metrics.baselinePassed());

    EXPECT_FALSE(metrics.wasActivated());
    EXPECT_FALSE(metrics.wasDetected());

    EXPECT_FALSE(
        metrics.firstActivationOperation.has_value()
    );

    EXPECT_FALSE(
        metrics.firstDetectionOperation.has_value()
    );

    EXPECT_FALSE(
        metrics.detectionLatency().has_value()
    );
}

// TEST 2 - Verify write corruption activates and is detected.
TEST(FaultCampaignRunnerTest, WriteCorruptionDetected) {

    auto config =
        makeConfiguration(FaultType::CorruptWriteData);

    auto result = FaultCampaignRunner::run(config);

    const auto& metrics = result.metrics;

    EXPECT_TRUE(metrics.baselinePassed());

    EXPECT_TRUE(metrics.wasActivated());
    EXPECT_TRUE(metrics.wasDetected());
    EXPECT_TRUE(metrics.activatedAndDetected());

    EXPECT_GT(metrics.faultActivations, 0);
    EXPECT_GT(metrics.failedOperations, 0);
    EXPECT_GT(metrics.dataViolations, 0);

    EXPECT_EQ(
        metrics.faultActivations,
        metrics.activatingOperations
    );
}

// TEST 3 - Verify remote invalidation cannot activate with one core.
TEST(FaultCampaignRunnerTest, FaultNotActivated) {

    auto config =
        makeConfiguration(FaultType::SkipInvalidation);

    config.experiment.coreCount = 1;

    auto result = FaultCampaignRunner::run(config);

    const auto& metrics = result.metrics;

    EXPECT_EQ(metrics.totalOperations, 100);
    EXPECT_EQ(metrics.faultActivations, 0);
    EXPECT_EQ(metrics.activatingOperations, 0);
    EXPECT_EQ(metrics.failedOperations, 0);

    EXPECT_TRUE(metrics.baselinePassed());

    EXPECT_FALSE(metrics.wasActivated());
    EXPECT_FALSE(metrics.wasDetected());
    EXPECT_FALSE(metrics.activatedAndDetected());

    EXPECT_FALSE(
        metrics.detectionLatency().has_value()
    );
}

// TEST 4 - Verify write corruption is detected at its first activation.
TEST(FaultCampaignRunnerTest, ImmediateDetectionLatency) {

    auto config =
        makeConfiguration(FaultType::CorruptWriteData);

    auto result = FaultCampaignRunner::run(config);

    const auto& metrics = result.metrics;

    ASSERT_TRUE(metrics.activatedAndDetected());

    ASSERT_TRUE(
        metrics.firstActivationOperation.has_value()
    );

    ASSERT_TRUE(
        metrics.firstDetectionOperation.has_value()
    );

    EXPECT_EQ(
        metrics.firstActivationOperation,
        metrics.firstDetectionOperation
    );

    ASSERT_TRUE(
        metrics.detectionLatency().has_value()
    );

    EXPECT_EQ(metrics.detectionLatency().value(), 0);
}

// TEST 5 - Verify campaign metric accounting remains consistent.
TEST(FaultCampaignRunnerTest, MetricAccounting) {

    auto config =
        makeConfiguration(FaultType::CorruptWriteData);

    auto result = FaultCampaignRunner::run(config);

    const auto& metrics = result.metrics;

    EXPECT_EQ(metrics.totalOperations, 100);

    EXPECT_LE(
        metrics.activatingOperations,
        metrics.totalOperations
    );

    EXPECT_LE(
        metrics.failedOperations,
        metrics.totalOperations
    );

    EXPECT_GE(
        metrics.faultActivations,
        metrics.activatingOperations
    );

    EXPECT_GE(
        metrics.totalViolations(),
        metrics.failedOperations
    );

    EXPECT_LE(
        metrics.invariantDetectionOperations,
        metrics.failedOperations
    );

    EXPECT_LE(
        metrics.dataDetectionOperations,
        metrics.failedOperations
    );

    EXPECT_LE(
        metrics.transitionDetectionOperations,
        metrics.failedOperations
    );

    EXPECT_GE(
        metrics.invariantDetectionOperations +
        metrics.dataDetectionOperations +
        metrics.transitionDetectionOperations,
        metrics.failedOperations
    );

    EXPECT_LE(
        metrics.invariantDetectionOperations,
        metrics.invariantViolations
    );

    EXPECT_LE(
        metrics.dataDetectionOperations,
        metrics.dataViolations
    );

    EXPECT_LE(
        metrics.transitionDetectionOperations,
        metrics.transitionViolations
    );

    EXPECT_TRUE(metrics.baselinePassed());
}

// TEST 6 - Verify identical configurations produce identical metrics.
TEST(FaultCampaignRunnerTest, Reproducibility) {

    auto config =
        makeConfiguration(FaultType::CorruptWriteData);

    auto first = FaultCampaignRunner::run(config);
    auto second = FaultCampaignRunner::run(config);

    const auto& a = first.metrics;
    const auto& b = second.metrics;

    EXPECT_EQ(a.totalOperations, b.totalOperations);

    EXPECT_EQ(a.faultActivations, b.faultActivations);

    EXPECT_EQ(
        a.activatingOperations,
        b.activatingOperations
    );

    EXPECT_EQ(a.failedOperations, b.failedOperations);

    EXPECT_EQ(
        a.invariantViolations,
        b.invariantViolations
    );

    EXPECT_EQ(a.dataViolations, b.dataViolations);

    EXPECT_EQ(
        a.transitionViolations,
        b.transitionViolations
    );

    EXPECT_EQ(
        a.invariantDetectionOperations,
        b.invariantDetectionOperations
    );

    EXPECT_EQ(
        a.dataDetectionOperations,
        b.dataDetectionOperations
    );

    EXPECT_EQ(
        a.transitionDetectionOperations,
        b.transitionDetectionOperations
    );

    EXPECT_EQ(
        a.firstActivationOperation,
        b.firstActivationOperation
    );

    EXPECT_EQ(
        a.firstDetectionOperation,
        b.firstDetectionOperation
    );

    EXPECT_EQ(
        a.detectionLatency(),
        b.detectionLatency()
    );

    EXPECT_EQ(
        a.baselineFailedOperations,
        b.baselineFailedOperations
    );
}

// TEST 7 - Verify metrics represent activated but undetected faults.
TEST(FaultCampaignRunnerTest, UndetectedActivationMetrics) {

    FaultCampaignMetrics metrics;

    metrics.totalOperations = 10;
    metrics.faultActivations = 2;
    metrics.activatingOperations = 1;
    metrics.firstActivationOperation = 4;

    EXPECT_TRUE(metrics.wasActivated());
    EXPECT_FALSE(metrics.wasDetected());
    EXPECT_FALSE(metrics.activatedAndDetected());

    EXPECT_TRUE(metrics.baselinePassed());

    EXPECT_FALSE(
        metrics.detectionLatency().has_value()
    );
}

// TEST 8 - Verify invalid attribution and delayed detection metrics.
TEST(FaultCampaignRunnerTest, DetectionAttribution) {

    FaultCampaignMetrics metrics;

    metrics.totalOperations = 20;
    metrics.faultActivations = 1;
    metrics.activatingOperations = 1;
    metrics.failedOperations = 1;

    metrics.firstActivationOperation = 5;
    metrics.firstDetectionOperation = 8;

    EXPECT_TRUE(metrics.activatedAndDetected());

    ASSERT_TRUE(
        metrics.detectionLatency().has_value()
    );

    EXPECT_EQ(metrics.detectionLatency().value(), 3);

    // A failing baseline invalidates detection attribution.
    metrics.baselineFailedOperations = 1;

    EXPECT_FALSE(metrics.baselinePassed());
    EXPECT_FALSE(metrics.activatedAndDetected());

    EXPECT_FALSE(
        metrics.detectionLatency().has_value()
    );

    // Detection preceding activation is also invalid.
    metrics.baselineFailedOperations = 0;
    metrics.firstDetectionOperation = 3;

    EXPECT_FALSE(metrics.activatedAndDetected());

    EXPECT_FALSE(
        metrics.detectionLatency().has_value()
    );
}
// TEST 9 - Verify global scope remains the default.
TEST(FaultCampaignRunnerTest, DefaultVerificationScope) {

    FaultCampaignConfiguration config;

    EXPECT_EQ(
        config.scope,
        VerificationScope::AllTrackedAddresses
    );
}

// TEST 10 - Verify local scope detects write corruption.
TEST(FaultCampaignRunnerTest, LocalScopeDetectsFault) {

    auto config =
        makeConfiguration(FaultType::CorruptWriteData);

    config.scope = VerificationScope::AccessedAddress;

    auto result = FaultCampaignRunner::run(config);

    EXPECT_TRUE(result.metrics.baselinePassed());
    EXPECT_TRUE(result.metrics.activatedAndDetected());
    EXPECT_GT(result.metrics.dataViolations, 0);
}

// TEST 11 - Verify explicit global scope detects faults.
TEST(FaultCampaignRunnerTest, GlobalScopeDetectsFault) {

    auto config =
        makeConfiguration(FaultType::CorruptWriteData);

    config.scope =
        VerificationScope::AllTrackedAddresses;

    auto result = FaultCampaignRunner::run(config);

    EXPECT_TRUE(result.metrics.baselinePassed());
    EXPECT_TRUE(result.metrics.activatedAndDetected());
    EXPECT_GT(result.metrics.dataViolations, 0);
}

// TEST 12 - Verify identical fault activation across scopes.
TEST(FaultCampaignRunnerTest, ScopeActivationConsistency) {

    auto config =
        makeConfiguration(FaultType::CorruptWriteData);

    config.scope = VerificationScope::AccessedAddress;

    auto local = FaultCampaignRunner::run(config);

    config.scope =
        VerificationScope::AllTrackedAddresses;

    auto global = FaultCampaignRunner::run(config);

    EXPECT_GT(local.metrics.faultActivations, 0);

    EXPECT_EQ(
        local.metrics.faultActivations,
        global.metrics.faultActivations
    );

    EXPECT_EQ(
        local.metrics.activatingOperations,
        global.metrics.activatingOperations
    );

    EXPECT_EQ(
        local.metrics.firstActivationOperation,
        global.metrics.firstActivationOperation
    );
}

// TEST 13 - Verify both scopes pass fault-free execution.
TEST(FaultCampaignRunnerTest, BothScopesPassFaultFree) {

    auto config = makeConfiguration(FaultType::None);

    config.scope = VerificationScope::AccessedAddress;

    auto local = FaultCampaignRunner::run(config);

    config.scope =
        VerificationScope::AllTrackedAddresses;

    auto global = FaultCampaignRunner::run(config);

    EXPECT_TRUE(local.metrics.baselinePassed());
    EXPECT_TRUE(global.metrics.baselinePassed());

    EXPECT_EQ(local.metrics.totalViolations(), 0);
    EXPECT_EQ(global.metrics.totalViolations(), 0);

    EXPECT_EQ(local.metrics.failedOperations, 0);
    EXPECT_EQ(global.metrics.failedOperations, 0);
}

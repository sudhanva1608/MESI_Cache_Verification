#include <gtest/gtest.h>

#include "../../src/verification/checker_mask.h"
#include "../../src/metrics/checker_ablation_metrics.h"
#include "../../src/experiments/fault_campaign_runner.h"

namespace {

FaultCampaignConfiguration makeAblationConfiguration(
    FaultType fault
) {
    FaultCampaignConfiguration config;

    config.experiment.coreCount = 2;
    config.experiment.operationCount = 1000;
    config.experiment.addresses = {0, 1, 2, 3};

    config.experiment.workloadSeed = 42;
    config.experiment.schedulingSeed = 43;

    config.experiment.workload =
        WorkloadPattern::Random;

    config.experiment.schedulingPolicy =
        SchedulingPolicy::Sequential;

    config.fault.type = fault;

    return config;
}

}

// TEST 1 - Verify checker bitmask intersection.
TEST(CheckerAblationTest, MaskIntersection) {

    CheckerMask detected =
        CheckerMasks::Invariant |
        CheckerMasks::Transition;

    EXPECT_EQ(detected, 5);

    EXPECT_TRUE(hasDetection(
        detected, CheckerMasks::Invariant
    ));

    EXPECT_FALSE(hasDetection(
        detected, CheckerMasks::Data
    ));

    EXPECT_TRUE(hasDetection(
        detected, CheckerMasks::Transition
    ));

    EXPECT_TRUE(hasDetection(
        detected, CheckerMasks::All
    ));

    EXPECT_FALSE(hasDetection(
        detected, CheckerMasks::None
    ));

    EXPECT_FALSE(hasDetection(
        CheckerMasks::None, CheckerMasks::All
    ));
}

// TEST 2 - Verify detection accounting and first detection.
TEST(CheckerAblationTest, DetectionAccounting) {

    CheckerAblationMetrics metrics;

    EXPECT_FALSE(metrics.wasDetected());

    metrics.recordDetection(3);
    metrics.recordDetection(5);
    metrics.recordDetection(8);

    EXPECT_TRUE(metrics.wasDetected());
    EXPECT_EQ(metrics.failedOperations, 3);

    ASSERT_TRUE(
        metrics.firstDetectionOperation.has_value()
    );

    EXPECT_EQ(
        metrics.firstDetectionOperation.value(), 3
    );
}

// TEST 3 - Verify detection latency and undefined cases.
TEST(CheckerAblationTest, DetectionLatency) {

    CheckerAblationMetrics metrics;

    EXPECT_FALSE(
        metrics.detectionLatency(2).has_value()
    );

    metrics.recordDetection(5);

    EXPECT_EQ(metrics.detectionLatency(2).value(), 3);
    EXPECT_EQ(metrics.detectionLatency(5).value(), 0);

    EXPECT_FALSE(
        metrics.detectionLatency(7).has_value()
    );

    EXPECT_FALSE(
        metrics.detectionLatency(std::nullopt).has_value()
    );
}

// TEST 4 - Verify all-checker metrics match campaign metrics.
TEST(CheckerAblationTest, AllCheckerEquivalence) {

    auto config = makeAblationConfiguration(
        FaultType::SkipInvalidation
    );

    auto result = FaultCampaignRunner::run(config);

    const auto& m = result.metrics;

    ASSERT_TRUE(m.activatedAndDetected());

    const auto& all =
        m.ablationMetrics[CheckerMasks::All];

    EXPECT_EQ(
        all.failedOperations,
        m.failedOperations
    );

    EXPECT_EQ(
        all.firstDetectionOperation,
        m.firstDetectionOperation
    );

    EXPECT_EQ(
        all.detectionLatency(m.firstActivationOperation),
        m.detectionLatency()
    );
}

// TEST 5 - Verify individual checker accounting.
TEST(CheckerAblationTest, IndividualCheckerEquivalence) {

    auto config = makeAblationConfiguration(
        FaultType::StaleReadData
    );

    auto result = FaultCampaignRunner::run(config);

    const auto& m = result.metrics;

    ASSERT_TRUE(m.activatedAndDetected());

    EXPECT_EQ(
        m.ablationMetrics[CheckerMasks::Invariant]
            .failedOperations,
        m.invariantDetectionOperations
    );

    EXPECT_EQ(
        m.ablationMetrics[CheckerMasks::Data]
            .failedOperations,
        m.dataDetectionOperations
    );

    EXPECT_EQ(
        m.ablationMetrics[CheckerMasks::Transition]
            .failedOperations,
        m.transitionDetectionOperations
    );
}

// TEST 6 - Verify monotonicity for every checker subset.
TEST(CheckerAblationTest, Monotonicity) {

    auto config = makeAblationConfiguration(
        FaultType::SkipInvalidation
    );

    auto result = FaultCampaignRunner::run(config);

    const auto& m = result.metrics;

    ASSERT_TRUE(m.activatedAndDetected());

    for (CheckerMask a = 1;
         a <= CheckerMasks::All; ++a) {

        for (CheckerMask b = 1;
             b <= CheckerMasks::All; ++b) {

            // Check whether a is a subset of b.
            if ((a & b) == a) {

                const auto& subset =
                    m.ablationMetrics[a];

                const auto& superset =
                    m.ablationMetrics[b];

                EXPECT_LE(
                    subset.failedOperations,
                    superset.failedOperations
                );

                if (subset.wasDetected()) {

                    ASSERT_TRUE(
                        superset.wasDetected()
                    );

                    ASSERT_TRUE(
                        subset.firstDetectionOperation
                            .has_value()
                    );

                    ASSERT_TRUE(
                        superset.firstDetectionOperation
                            .has_value()
                    );

                    EXPECT_LE(
                        superset.firstDetectionOperation
                            .value(),
                        subset.firstDetectionOperation
                            .value()
                    );
                }
            }
        }
    }
}

// TEST 7 - Verify fault-disabled runs produce no ablation detections.
TEST(CheckerAblationTest, FaultDisabledCampaign) {

    auto config = makeAblationConfiguration(
        FaultType::None
    );

    auto result = FaultCampaignRunner::run(config);

    const auto& m = result.metrics;

    EXPECT_TRUE(m.baselinePassed());
    EXPECT_FALSE(m.wasDetected());

    for (CheckerMask mask = 0;
         mask <= CheckerMasks::All; ++mask) {

        const auto& ablation =
            m.ablationMetrics[mask];

        EXPECT_EQ(ablation.failedOperations, 0);
        EXPECT_FALSE(ablation.wasDetected());

        EXPECT_FALSE(
            ablation.firstDetectionOperation.has_value()
        );
    }
}

// TEST 8 - Verify metadata corruption requires transition checking.
TEST(CheckerAblationTest, TransitionCheckerContribution) {

    auto config = makeAblationConfiguration(
        FaultType::IncorrectBusAction
    );

    auto result = FaultCampaignRunner::run(config);

    const auto& m = result.metrics;

    ASSERT_TRUE(m.activatedAndDetected());

    for (CheckerMask mask = 1;
         mask <= CheckerMasks::All; ++mask) {

        bool includesTransition =
            (mask & CheckerMasks::Transition) != 0;

        EXPECT_EQ(
            m.ablationMetrics[mask].wasDetected(),
            includesTransition
        );
    }

    EXPECT_EQ(
        m.ablationMetrics[CheckerMasks::None]
            .failedOperations,
        0
    );
}
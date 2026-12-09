#include <gtest/gtest.h>

#include "../../src/coverage/coverage_collector.h"

// TEST 1 - Verify an empty collector has zero coverage.
TEST(CoverageCollectorTest, EmptyCollector) {

    CoverageCollector collector;

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.totalOperations, 0);

    EXPECT_TRUE(metrics.operationHits.empty());
    EXPECT_TRUE(metrics.stateHits.empty());
    EXPECT_TRUE(metrics.requesterTransitionHits.empty());

    EXPECT_EQ(metrics.unexpectedRequesterTransitions, 0);

    EXPECT_DOUBLE_EQ(
        collector.getOperationCoverage(), 0.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getStateCoverage(), 0.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getRequesterTransitionCoverage(), 0.0
    );
}

// TEST 2 - Verify the expected requester transition catalogue.
TEST(CoverageCollectorTest, ExpectedTransitionCatalogue) {

    const auto& expected =
        CoverageCollector::getExpectedRequesterTransitions();

    EXPECT_EQ(expected.size(), 9);

    EXPECT_EQ(expected.count({
        MESIState::Invalid,
        Operation::Read,
        MESIState::Exclusive
    }), 1);

    EXPECT_EQ(expected.count({
        MESIState::Shared,
        Operation::Write,
        MESIState::Modified
    }), 1);

    EXPECT_EQ(expected.count({
        MESIState::Modified,
        Operation::Read,
        MESIState::Invalid
    }), 0);
}

// TEST 3 - Verify processor operation coverage.
TEST(CoverageCollectorTest, OperationCoverage) {

    CoverageCollector collector;

    collector.record(
        Operation::Read,
        MESIState::Invalid,
        MESIState::Exclusive
    );

    EXPECT_DOUBLE_EQ(
        collector.getOperationCoverage(), 50.0
    );

    collector.record(
        Operation::Write,
        MESIState::Exclusive,
        MESIState::Modified
    );

    EXPECT_DOUBLE_EQ(
        collector.getOperationCoverage(), 100.0
    );

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.operationHits.at(Operation::Read), 1);
    EXPECT_EQ(metrics.operationHits.at(Operation::Write), 1);
}

// TEST 4 - Verify pre/post requester state coverage.
TEST(CoverageCollectorTest, StateCoverage) {

    CoverageCollector collector;

    collector.record(
        Operation::Read,
        MESIState::Invalid,
        MESIState::Exclusive
    );

    EXPECT_DOUBLE_EQ(
        collector.getStateCoverage(), 50.0
    );

    collector.record(
        Operation::Write,
        MESIState::Exclusive,
        MESIState::Modified
    );

    EXPECT_DOUBLE_EQ(
        collector.getStateCoverage(), 75.0
    );

    collector.record(
        Operation::Read,
        MESIState::Invalid,
        MESIState::Shared
    );

    EXPECT_DOUBLE_EQ(
        collector.getStateCoverage(), 100.0
    );

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.stateHits.at(MESIState::Invalid), 2);
    EXPECT_EQ(metrics.stateHits.at(MESIState::Exclusive), 2);
    EXPECT_EQ(metrics.stateHits.at(MESIState::Modified), 1);
    EXPECT_EQ(metrics.stateHits.at(MESIState::Shared), 1);
}

// TEST 5 - Verify distinct requester transition coverage.
TEST(CoverageCollectorTest, RequesterTransitionCoverage) {

    CoverageCollector collector;

    collector.record(
        Operation::Read,
        MESIState::Invalid,
        MESIState::Exclusive
    );

    collector.record(
        Operation::Write,
        MESIState::Exclusive,
        MESIState::Modified
    );

    collector.record(
        Operation::Read,
        MESIState::Modified,
        MESIState::Modified
    );

    EXPECT_EQ(
        collector.getCoveredRequesterTransitions(), 3
    );

    EXPECT_NEAR(
        collector.getRequesterTransitionCoverage(),
        100.0 / 3.0,
        1e-9
    );

    EXPECT_EQ(
        collector.getMetrics()
            .unexpectedRequesterTransitions,
        0
    );
}

// TEST 6 - Verify repeated hits do not increase bin coverage.
TEST(CoverageCollectorTest, RepeatedTransitionHits) {

    CoverageCollector collector;

    for (int i = 0; i < 100; ++i) {

        collector.record(
            Operation::Write,
            MESIState::Modified,
            MESIState::Modified
        );
    }

    const auto& metrics = collector.getMetrics();

    RequesterTransitionBin bin{
        MESIState::Modified,
        Operation::Write,
        MESIState::Modified
    };

    EXPECT_EQ(metrics.totalOperations, 100);

    EXPECT_EQ(
        metrics.requesterTransitionHits.at(bin), 100
    );

    EXPECT_EQ(
        metrics.stateHits.at(MESIState::Modified), 200
    );

    EXPECT_EQ(
        collector.getCoveredRequesterTransitions(), 1
    );

    EXPECT_NEAR(
        collector.getRequesterTransitionCoverage(),
        100.0 / 9.0,
        1e-9
    );
}

// TEST 7 - Verify unexpected transitions do not inflate coverage.
TEST(CoverageCollectorTest, UnexpectedTransitionHandling) {

    CoverageCollector collector;

    collector.record(
        Operation::Read,
        MESIState::Invalid,
        MESIState::Exclusive
    );

    for (int i = 0; i < 10; ++i) {

        collector.record(
            Operation::Read,
            MESIState::Modified,
            MESIState::Invalid
        );
    }

    const auto& metrics = collector.getMetrics();

    RequesterTransitionBin unexpectedBin{
        MESIState::Modified,
        Operation::Read,
        MESIState::Invalid
    };

    EXPECT_EQ(metrics.totalOperations, 11);

    EXPECT_EQ(
        metrics.requesterTransitionHits.size(), 2
    );

    EXPECT_EQ(
        metrics.requesterTransitionHits.at(unexpectedBin),
        10
    );

    EXPECT_EQ(
        metrics.unexpectedRequesterTransitions, 10
    );

    EXPECT_EQ(
        collector.getCoveredRequesterTransitions(), 1
    );

    EXPECT_NEAR(
        collector.getRequesterTransitionCoverage(),
        100.0 / 9.0,
        1e-9
    );
}

// TEST 8 - Verify all nine expected bins achieve full coverage.
TEST(CoverageCollectorTest, CompleteRequesterCoverage) {

    CoverageCollector collector;

    collector.record(Operation::Read,
        MESIState::Invalid, MESIState::Exclusive);

    collector.record(Operation::Read,
        MESIState::Invalid, MESIState::Shared);

    collector.record(Operation::Write,
        MESIState::Invalid, MESIState::Modified);

    collector.record(Operation::Read,
        MESIState::Exclusive, MESIState::Exclusive);

    collector.record(Operation::Write,
        MESIState::Exclusive, MESIState::Modified);

    collector.record(Operation::Read,
        MESIState::Shared, MESIState::Shared);

    collector.record(Operation::Write,
        MESIState::Shared, MESIState::Modified);

    collector.record(Operation::Read,
        MESIState::Modified, MESIState::Modified);

    collector.record(Operation::Write,
        MESIState::Modified, MESIState::Modified);

    EXPECT_EQ(
        collector.getCoveredRequesterTransitions(), 9
    );

    EXPECT_DOUBLE_EQ(
        collector.getOperationCoverage(), 100.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getStateCoverage(), 100.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getRequesterTransitionCoverage(), 100.0
    );

    EXPECT_EQ(
        collector.getMetrics()
            .unexpectedRequesterTransitions,
        0
    );
}

// TEST 9 - Verify all coverage hit accounting identities.
TEST(CoverageCollectorTest, MetricAccounting) {

    CoverageCollector collector;

    collector.record(Operation::Read,
        MESIState::Invalid, MESIState::Shared);

    collector.record(Operation::Read,
        MESIState::Shared, MESIState::Shared);

    collector.record(Operation::Write,
        MESIState::Shared, MESIState::Modified);

    collector.record(Operation::Write,
        MESIState::Modified, MESIState::Modified);

    collector.record(Operation::Write,
        MESIState::Modified, MESIState::Modified);

    const auto& metrics = collector.getMetrics();

    std::size_t operationHits = 0;
    std::size_t stateHits = 0;
    std::size_t transitionHits = 0;

    for (const auto& entry : metrics.operationHits) {
        operationHits += entry.second;
    }

    for (const auto& entry : metrics.stateHits) {
        stateHits += entry.second;
    }

    for (const auto& entry :
         metrics.requesterTransitionHits) {
        transitionHits += entry.second;
    }

    EXPECT_EQ(metrics.totalOperations, 5);

    EXPECT_EQ(operationHits, metrics.totalOperations);

    EXPECT_EQ(stateHits, 2 * metrics.totalOperations);

    EXPECT_EQ(transitionHits, metrics.totalOperations);

    EXPECT_EQ(metrics.stateHits.at(MESIState::Shared), 4);
    EXPECT_EQ(metrics.stateHits.at(MESIState::Modified), 5);

    EXPECT_EQ(
        collector.getCoveredRequesterTransitions(), 4
    );

    EXPECT_EQ(metrics.unexpectedRequesterTransitions, 0);
}

// TEST 10 - Verify reset clears all collected observations.
TEST(CoverageCollectorTest, ResetCollector) {

    CoverageCollector collector;

    collector.record(
        Operation::Read,
        MESIState::Invalid,
        MESIState::Exclusive
    );

    collector.record(
        Operation::Read,
        MESIState::Modified,
        MESIState::Invalid
    );

    collector.reset();

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.totalOperations, 0);

    EXPECT_TRUE(metrics.operationHits.empty());
    EXPECT_TRUE(metrics.stateHits.empty());
    EXPECT_TRUE(metrics.requesterTransitionHits.empty());

    EXPECT_EQ(metrics.unexpectedRequesterTransitions, 0);

    EXPECT_EQ(
        collector.getCoveredRequesterTransitions(), 0
    );

    EXPECT_DOUBLE_EQ(
        collector.getOperationCoverage(), 0.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getStateCoverage(), 0.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getRequesterTransitionCoverage(), 0.0
    );
}
// TEST 11 - Verify extended coverage is initially empty.
TEST(CoverageCollectorTest, EmptyExtendedCoverage) {

    CoverageCollector collector;

    const auto& metrics = collector.getMetrics();

    EXPECT_TRUE(metrics.actionHits.empty());
    EXPECT_TRUE(metrics.remoteTransitionHits.empty());
    EXPECT_TRUE(metrics.crossCoverageHits.empty());

    EXPECT_EQ(metrics.totalRemoteTransitions, 0);
    EXPECT_EQ(metrics.unexpectedRemoteTransitions, 0);
    EXPECT_EQ(metrics.unexpectedCrossTransitions, 0);

    EXPECT_DOUBLE_EQ(collector.getActionCoverage(), 0.0);

    EXPECT_DOUBLE_EQ(
        collector.getRemoteTransitionCoverage(), 0.0
    );

    EXPECT_DOUBLE_EQ(collector.getCrossCoverage(), 0.0);
}

// TEST 12 - Verify all four coherence action bins.
TEST(CoverageCollectorTest, CoherenceActionCoverage) {

    CoverageCollector collector;

    collector.recordAction(
        Operation::Read,
        MESIState::Invalid,
        CoherenceAction::BusRd,
        MESIState::Exclusive
    );

    EXPECT_DOUBLE_EQ(
        collector.getActionCoverage(), 25.0
    );

    collector.recordAction(
        Operation::Write,
        MESIState::Invalid,
        CoherenceAction::BusRdX,
        MESIState::Modified
    );

    EXPECT_DOUBLE_EQ(
        collector.getActionCoverage(), 50.0
    );

    collector.recordAction(
        Operation::Write,
        MESIState::Shared,
        CoherenceAction::BusUpgr,
        MESIState::Modified
    );

    EXPECT_DOUBLE_EQ(
        collector.getActionCoverage(), 75.0
    );

    collector.recordAction(
        Operation::Read,
        MESIState::Modified,
        CoherenceAction::None,
        MESIState::Modified
    );

    EXPECT_EQ(collector.getCoveredActions(), 4);

    EXPECT_DOUBLE_EQ(
        collector.getActionCoverage(), 100.0
    );
}

// TEST 13 - Verify repeated actions do not inflate coverage.
TEST(CoverageCollectorTest, RepeatedActionHits) {

    CoverageCollector collector;

    for (int i = 0; i < 100; ++i) {

        collector.recordAction(
            Operation::Read,
            MESIState::Invalid,
            CoherenceAction::BusRd,
            MESIState::Exclusive
        );
    }

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(
        metrics.actionHits.at(CoherenceAction::BusRd),
        100
    );

    EXPECT_EQ(collector.getCoveredActions(), 1);

    EXPECT_DOUBLE_EQ(
        collector.getActionCoverage(), 25.0
    );

    EXPECT_EQ(
        collector.getCoveredCrossTransitions(), 1
    );
}

// TEST 14 - Verify the five expected remote transition bins.
TEST(CoverageCollectorTest, RemoteTransitionCatalogue) {

    const auto& expected =
        CoverageCollector::getExpectedRemoteTransitions();

    EXPECT_EQ(expected.size(), 5);

    EXPECT_EQ(expected.count({
        MESIState::Modified, MESIState::Shared
    }), 1);

    EXPECT_EQ(expected.count({
        MESIState::Exclusive, MESIState::Shared
    }), 1);

    EXPECT_EQ(expected.count({
        MESIState::Modified, MESIState::Invalid
    }), 1);

    EXPECT_EQ(expected.count({
        MESIState::Exclusive, MESIState::Invalid
    }), 1);

    EXPECT_EQ(expected.count({
        MESIState::Shared, MESIState::Invalid
    }), 1);

    EXPECT_EQ(expected.count({
        MESIState::Invalid, MESIState::Modified
    }), 0);
}

// TEST 15 - Verify complete remote transition coverage.
TEST(CoverageCollectorTest, RemoteTransitionCoverage) {

    CoverageCollector collector;

    collector.recordRemoteTransition(
        MESIState::Modified, MESIState::Shared
    );

    EXPECT_DOUBLE_EQ(
        collector.getRemoteTransitionCoverage(), 20.0
    );

    collector.recordRemoteTransition(
        MESIState::Exclusive, MESIState::Shared
    );

    collector.recordRemoteTransition(
        MESIState::Modified, MESIState::Invalid
    );

    collector.recordRemoteTransition(
        MESIState::Exclusive, MESIState::Invalid
    );

    collector.recordRemoteTransition(
        MESIState::Shared, MESIState::Invalid
    );

    // Repeat an existing bin.
    collector.recordRemoteTransition(
        MESIState::Shared, MESIState::Invalid
    );

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.totalRemoteTransitions, 6);

    EXPECT_EQ(
        metrics.remoteTransitionHits.size(), 5
    );

    EXPECT_EQ(
        collector.getCoveredRemoteTransitions(), 5
    );

    EXPECT_DOUBLE_EQ(
        collector.getRemoteTransitionCoverage(), 100.0
    );

    EXPECT_EQ(metrics.unexpectedRemoteTransitions, 0);
}

// TEST 16 - Verify unchanged remote states are not counted.
TEST(CoverageCollectorTest, UnchangedRemoteStates) {

    CoverageCollector collector;

    collector.recordRemoteTransition(
        MESIState::Invalid, MESIState::Invalid
    );

    collector.recordRemoteTransition(
        MESIState::Shared, MESIState::Shared
    );

    collector.recordRemoteTransition(
        MESIState::Exclusive, MESIState::Exclusive
    );

    collector.recordRemoteTransition(
        MESIState::Modified, MESIState::Modified
    );

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.totalRemoteTransitions, 0);
    EXPECT_TRUE(metrics.remoteTransitionHits.empty());
    EXPECT_EQ(metrics.unexpectedRemoteTransitions, 0);

    EXPECT_DOUBLE_EQ(
        collector.getRemoteTransitionCoverage(), 0.0
    );
}

// TEST 17 - Verify unexpected remote transitions are retained.
TEST(CoverageCollectorTest, UnexpectedRemoteTransitions) {

    CoverageCollector collector;

    collector.recordRemoteTransition(
        MESIState::Shared, MESIState::Invalid
    );

    for (int i = 0; i < 3; ++i) {

        collector.recordRemoteTransition(
            MESIState::Invalid, MESIState::Modified
        );
    }

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.totalRemoteTransitions, 4);

    EXPECT_EQ(metrics.remoteTransitionHits.size(), 2);

    EXPECT_EQ(metrics.unexpectedRemoteTransitions, 3);

    EXPECT_EQ(
        collector.getCoveredRemoteTransitions(), 1
    );

    EXPECT_DOUBLE_EQ(
        collector.getRemoteTransitionCoverage(), 20.0
    );
}

// TEST 18 - Verify all nine expected cross coverage bins.
TEST(CoverageCollectorTest, CompleteCrossCoverage) {

    CoverageCollector collector;

    using S = MESIState;
    using O = Operation;
    using A = CoherenceAction;

    collector.recordAction(
        O::Read, S::Invalid, A::BusRd, S::Exclusive
    );

    collector.recordAction(
        O::Read, S::Invalid, A::BusRd, S::Shared
    );

    collector.recordAction(
        O::Write, S::Invalid, A::BusRdX, S::Modified
    );

    collector.recordAction(
        O::Read, S::Exclusive, A::None, S::Exclusive
    );

    collector.recordAction(
        O::Write, S::Exclusive, A::None, S::Modified
    );

    collector.recordAction(
        O::Read, S::Shared, A::None, S::Shared
    );

    collector.recordAction(
        O::Write, S::Shared, A::BusUpgr, S::Modified
    );

    collector.recordAction(
        O::Read, S::Modified, A::None, S::Modified
    );

    collector.recordAction(
        O::Write, S::Modified, A::None, S::Modified
    );

    EXPECT_EQ(
        CoverageCollector::getExpectedCrossTransitions()
            .size(),
        9
    );

    EXPECT_EQ(
        collector.getCoveredCrossTransitions(), 9
    );

    EXPECT_DOUBLE_EQ(
        collector.getCrossCoverage(), 100.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getActionCoverage(), 100.0
    );

    EXPECT_EQ(
        collector.getMetrics().unexpectedCrossTransitions,
        0
    );
}

// TEST 19 - Verify incorrect action metadata forms an unexpected cross bin.
TEST(CoverageCollectorTest, UnexpectedCrossCoverage) {

    CoverageCollector collector;

    // Correct Shared-to-Modified upgrade.
    collector.recordAction(
        Operation::Write,
        MESIState::Shared,
        CoherenceAction::BusUpgr,
        MESIState::Modified
    );

    // Incorrect action, resembling our F06 fault.
    collector.recordAction(
        Operation::Write,
        MESIState::Shared,
        CoherenceAction::BusRdX,
        MESIState::Modified
    );

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.crossCoverageHits.size(), 2);

    EXPECT_EQ(metrics.unexpectedCrossTransitions, 1);

    EXPECT_EQ(
        collector.getCoveredCrossTransitions(), 1
    );

    EXPECT_NEAR(
        collector.getCrossCoverage(),
        100.0 / 9.0,
        1e-9
    );

    EXPECT_EQ(collector.getCoveredActions(), 2);

    EXPECT_DOUBLE_EQ(
        collector.getActionCoverage(), 50.0
    );
}

// TEST 20 - Verify reset clears all extended coverage metrics.
TEST(CoverageCollectorTest, ExtendedCoverageReset) {

    CoverageCollector collector;

    collector.recordAction(
        Operation::Write,
        MESIState::Shared,
        CoherenceAction::BusRdX,
        MESIState::Modified
    );

    collector.recordRemoteTransition(
        MESIState::Shared, MESIState::Invalid
    );

    collector.recordRemoteTransition(
        MESIState::Invalid, MESIState::Modified
    );

    collector.recordInvalidActionObservation();
    collector.reset();

    const auto& metrics = collector.getMetrics();

    EXPECT_TRUE(metrics.actionHits.empty());
    EXPECT_TRUE(metrics.remoteTransitionHits.empty());
    EXPECT_TRUE(metrics.crossCoverageHits.empty());

    EXPECT_EQ(metrics.totalRemoteTransitions, 0);
    EXPECT_EQ(metrics.unexpectedRemoteTransitions, 0);
    EXPECT_EQ(metrics.unexpectedCrossTransitions, 0);
    EXPECT_EQ(metrics.invalidActionObservations, 0);

    EXPECT_DOUBLE_EQ(collector.getActionCoverage(), 0.0);

    EXPECT_DOUBLE_EQ(
        collector.getRemoteTransitionCoverage(), 0.0
    );

    EXPECT_DOUBLE_EQ(
        collector.getCrossCoverage(), 0.0
    );
}

// TEST 21 - Verify malformed action observations are counted diagnostically.
TEST(CoverageCollectorTest, InvalidActionObservation) {

    CoverageCollector collector;

    collector.recordInvalidActionObservation();
    collector.recordInvalidActionObservation();

    const auto& metrics = collector.getMetrics();

    EXPECT_EQ(metrics.invalidActionObservations, 2);

    // Invalid observations must not fabricate action or cross hits.
    EXPECT_TRUE(metrics.actionHits.empty());
    EXPECT_TRUE(metrics.crossCoverageHits.empty());

    EXPECT_EQ(collector.getCoveredActions(), 0);
    EXPECT_EQ(collector.getCoveredCrossTransitions(), 0);
}
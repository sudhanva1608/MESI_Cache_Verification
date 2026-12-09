#include "coverage_collector.h"

const std::set<RequesterTransitionBin>&
CoverageCollector::getExpectedRequesterTransitions() {

    static const std::set<RequesterTransitionBin> bins = {

        // Invalid state.
        {MESIState::Invalid,
         Operation::Read,
         MESIState::Exclusive},

        {MESIState::Invalid,
         Operation::Read,
         MESIState::Shared},

        {MESIState::Invalid,
         Operation::Write,
         MESIState::Modified},

        // Exclusive state.
        {MESIState::Exclusive,
         Operation::Read,
         MESIState::Exclusive},

        {MESIState::Exclusive,
         Operation::Write,
         MESIState::Modified},

        // Shared state.
        {MESIState::Shared,
         Operation::Read,
         MESIState::Shared},

        {MESIState::Shared,
         Operation::Write,
         MESIState::Modified},

        // Modified state.
        {MESIState::Modified,
         Operation::Read,
         MESIState::Modified},

        {MESIState::Modified,
         Operation::Write,
         MESIState::Modified}
    };

    return bins;
}

void CoverageCollector::record(
    Operation operation,
    MESIState stateBefore,
    MESIState stateAfter
) {
    ++metrics.totalOperations;

    // C01 - Record processor operation.
    ++metrics.operationHits[operation];

    // C02 - Record both requester state observations.
    ++metrics.stateHits[stateBefore];
    ++metrics.stateHits[stateAfter];

    // C03 - Record requester transition.
    RequesterTransitionBin bin{
        stateBefore,
        operation,
        stateAfter
    };

    ++metrics.requesterTransitionHits[bin];

    const auto& expected =
        getExpectedRequesterTransitions();

    if (expected.find(bin) == expected.end()) {
        ++metrics.unexpectedRequesterTransitions;
    }
}

const CoverageMetrics&
CoverageCollector::getMetrics() const {
    return metrics;
}

std::size_t
CoverageCollector::getCoveredRequesterTransitions() const {

    std::size_t covered = 0;

    for (const auto& bin :
         getExpectedRequesterTransitions()) {

        auto it =
            metrics.requesterTransitionHits.find(bin);

        if (it != metrics.requesterTransitionHits.end() &&
            it->second > 0) {

            ++covered;
        }
    }

    return covered;
}

double CoverageCollector::getOperationCoverage() const {

    std::size_t covered = 0;

    for (auto operation :
         {Operation::Read, Operation::Write}) {

        auto it = metrics.operationHits.find(operation);

        if (it != metrics.operationHits.end() &&
            it->second > 0) {

            ++covered;
        }
    }

    return CoverageMetrics::coveragePercent(covered, 2);
}

double CoverageCollector::getStateCoverage() const {

    std::size_t covered = 0;

    for (auto state : {
        MESIState::Modified,
        MESIState::Exclusive,
        MESIState::Shared,
        MESIState::Invalid
    }) {

        auto it = metrics.stateHits.find(state);

        if (it != metrics.stateHits.end() &&
            it->second > 0) {

            ++covered;
        }
    }

    return CoverageMetrics::coveragePercent(covered, 4);
}

double
CoverageCollector::getRequesterTransitionCoverage() const {

    return CoverageMetrics::coveragePercent(
        getCoveredRequesterTransitions(),
        getExpectedRequesterTransitions().size()
    );
}

void CoverageCollector::reset() {
    metrics = CoverageMetrics{};
}
const std::set<RemoteTransitionBin>&
CoverageCollector::getExpectedRemoteTransitions() {

    static const std::set<RemoteTransitionBin> bins = {

        {MESIState::Modified, MESIState::Shared},

        {MESIState::Exclusive, MESIState::Shared},

        {MESIState::Modified, MESIState::Invalid},

        {MESIState::Exclusive, MESIState::Invalid},

        {MESIState::Shared, MESIState::Invalid}
    };

    return bins;
}

const std::set<CrossCoverageBin>&
CoverageCollector::getExpectedCrossTransitions() {

    static const std::set<CrossCoverageBin> bins = {

        {MESIState::Invalid,
         Operation::Read,
         CoherenceAction::BusRd,
         MESIState::Exclusive},

        {MESIState::Invalid,
         Operation::Read,
         CoherenceAction::BusRd,
         MESIState::Shared},

        {MESIState::Invalid,
         Operation::Write,
         CoherenceAction::BusRdX,
         MESIState::Modified},

        {MESIState::Exclusive,
         Operation::Read,
         CoherenceAction::None,
         MESIState::Exclusive},

        {MESIState::Exclusive,
         Operation::Write,
         CoherenceAction::None,
         MESIState::Modified},

        {MESIState::Shared,
         Operation::Read,
         CoherenceAction::None,
         MESIState::Shared},

        {MESIState::Shared,
         Operation::Write,
         CoherenceAction::BusUpgr,
         MESIState::Modified},

        {MESIState::Modified,
         Operation::Read,
         CoherenceAction::None,
         MESIState::Modified},

        {MESIState::Modified,
         Operation::Write,
         CoherenceAction::None,
         MESIState::Modified}
    };

    return bins;
}

void CoverageCollector::recordAction(
    Operation operation,
    MESIState stateBefore,
    CoherenceAction action,
    MESIState stateAfter
) {

    // C04 - Record observed coherence action.
    ++metrics.actionHits[action];

    // C06 - Record observed cross coverage.
    CrossCoverageBin bin{
        stateBefore,
        operation,
        action,
        stateAfter
    };

    ++metrics.crossCoverageHits[bin];

    const auto& expected =
        getExpectedCrossTransitions();

    if (expected.find(bin) == expected.end()) {

        ++metrics.unexpectedCrossTransitions;
    }
}

void CoverageCollector::recordRemoteTransition(
    MESIState stateBefore,
    MESIState stateAfter
) {

    // C05 considers only actual state changes.
    if (stateBefore == stateAfter) {
        return;
    }

    RemoteTransitionBin bin{
        stateBefore,
        stateAfter
    };

    ++metrics.totalRemoteTransitions;
    ++metrics.remoteTransitionHits[bin];

    const auto& expected =
        getExpectedRemoteTransitions();

    if (expected.find(bin) == expected.end()) {

        ++metrics.unexpectedRemoteTransitions;
    }
}

std::size_t
CoverageCollector::getCoveredActions() const {

    std::size_t covered = 0;

    for (auto action : {
        CoherenceAction::None,
        CoherenceAction::BusRd,
        CoherenceAction::BusRdX,
        CoherenceAction::BusUpgr
    }) {

        auto it = metrics.actionHits.find(action);

        if (it != metrics.actionHits.end() &&
            it->second > 0) {

            ++covered;
        }
    }

    return covered;
}

std::size_t
CoverageCollector::getCoveredRemoteTransitions() const {

    std::size_t covered = 0;

    for (const auto& bin :
         getExpectedRemoteTransitions()) {

        auto it =
            metrics.remoteTransitionHits.find(bin);

        if (it != metrics.remoteTransitionHits.end() &&
            it->second > 0) {

            ++covered;
        }
    }

    return covered;
}

std::size_t
CoverageCollector::getCoveredCrossTransitions() const {

    std::size_t covered = 0;

    for (const auto& bin :
         getExpectedCrossTransitions()) {

        auto it =
            metrics.crossCoverageHits.find(bin);

        if (it != metrics.crossCoverageHits.end() &&
            it->second > 0) {

            ++covered;
        }
    }

    return covered;
}

double CoverageCollector::getActionCoverage() const {

    return CoverageMetrics::coveragePercent(
        getCoveredActions(),
        4
    );
}

double
CoverageCollector::getRemoteTransitionCoverage() const {

    return CoverageMetrics::coveragePercent(
        getCoveredRemoteTransitions(),
        getExpectedRemoteTransitions().size()
    );
}

double CoverageCollector::getCrossCoverage() const {

    return CoverageMetrics::coveragePercent(
        getCoveredCrossTransitions(),
        getExpectedCrossTransitions().size()
    );
}

void CoverageCollector::recordInvalidActionObservation() {
    ++metrics.invalidActionObservations;
}
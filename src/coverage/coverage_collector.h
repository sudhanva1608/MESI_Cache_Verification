#ifndef COVERAGE_COLLECTOR_H
#define COVERAGE_COLLECTOR_H

#include <set>

#include "../metrics/coverage_metrics.h"

class CoverageCollector {

private:

    CoverageMetrics metrics;

public:

    void record(
        Operation operation,
        MESIState stateBefore,
        MESIState stateAfter
    );

    const CoverageMetrics& getMetrics() const;

    static const std::set<RequesterTransitionBin>&
    getExpectedRequesterTransitions();

    std::size_t getCoveredRequesterTransitions() const;

    double getOperationCoverage() const;

    double getStateCoverage() const;

    double getRequesterTransitionCoverage() const;

    void reset();
    // Record coherence action and requester cross coverage.
    void recordAction(
        Operation operation,
        MESIState stateBefore,
        CoherenceAction action,
        MESIState stateAfter
    );

    // Record a remote cache state transition.
    void recordRemoteTransition(
        MESIState stateBefore,
        MESIState stateAfter
    );

    static const std::set<RemoteTransitionBin>&
    getExpectedRemoteTransitions();

    static const std::set<CrossCoverageBin>&
    getExpectedCrossTransitions();

    std::size_t getCoveredActions() const;

    std::size_t getCoveredRemoteTransitions() const;

    std::size_t getCoveredCrossTransitions() const;

    double getActionCoverage() const;

    double getRemoteTransitionCoverage() const;

    double getCrossCoverage() const;

    void recordInvalidActionObservation();
};

#endif
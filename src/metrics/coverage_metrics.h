#ifndef COVERAGE_METRICS_H
#define COVERAGE_METRICS_H

#include <cstddef>
#include <map>

#include "../coverage/coverage_bin.h"

struct CoverageMetrics {

    std::size_t totalOperations = 0;

    // C01 - Processor operation coverage.
    std::map<Operation, std::size_t>
        operationHits;

    // C02 - Requester pre/post-operation state coverage.
    std::map<MESIState, std::size_t>
        stateHits;

    // C03 - Requester operation-transition coverage.
    std::map<RequesterTransitionBin, std::size_t>
        requesterTransitionHits;

    std::size_t unexpectedRequesterTransitions = 0;

    // C04 - Coherence action coverage.
    std::map<CoherenceAction, std::size_t>
        actionHits;
    std::size_t invalidActionObservations = 0;

    // C05 - Remote state transition coverage.
    std::map<RemoteTransitionBin, std::size_t>
        remoteTransitionHits;

    std::size_t totalRemoteTransitions = 0;

    std::size_t unexpectedRemoteTransitions = 0;

    // C06 - Requester cross coverage.
    std::map<CrossCoverageBin, std::size_t>
        crossCoverageHits;

    std::size_t unexpectedCrossTransitions = 0;

    static double coveragePercent(
        std::size_t covered,
        std::size_t expected
    ) {
        if (expected == 0) {
            return 0.0;
        }

        return 100.0 *
            static_cast<double>(covered) / expected;
    }
};

#endif
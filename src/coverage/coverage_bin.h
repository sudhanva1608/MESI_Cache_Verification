#ifndef COVERAGE_BIN_H
#define COVERAGE_BIN_H

#include <tuple>

#include "../coherence/mesi_state.h"

struct RequesterTransitionBin {

    MESIState stateBefore;
    Operation operation;
    MESIState stateAfter;

    bool operator<(
        const RequesterTransitionBin& other
    ) const {

        return std::tie(
            stateBefore,
            operation,
            stateAfter
        ) < std::tie(
            other.stateBefore,
            other.operation,
            other.stateAfter
        );
    }
};
struct RemoteTransitionBin {

    MESIState stateBefore;
    MESIState stateAfter;

    bool operator<(
        const RemoteTransitionBin& other
    ) const {

        return std::tie(
            stateBefore,
            stateAfter
        ) < std::tie(
            other.stateBefore,
            other.stateAfter
        );
    }
};

struct CrossCoverageBin {

    MESIState stateBefore;
    Operation operation;
    CoherenceAction action;
    MESIState stateAfter;

    bool operator<(
        const CrossCoverageBin& other
    ) const {

        return std::tie(
            stateBefore,
            operation,
            action,
            stateAfter
        ) < std::tie(
            other.stateBefore,
            other.operation,
            other.action,
            other.stateAfter
        );
    }
};
#endif
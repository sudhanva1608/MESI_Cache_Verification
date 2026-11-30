#ifndef PROTOCOL_TRANSITION_CHECKER_H
#define PROTOCOL_TRANSITION_CHECKER_H

#include <cstddef>
#include <string>
#include <vector>
#include <set>

#include "cache_snapshot.h"
#include "../coherence/coherence_manager.h"
#include "../simulator/operation_record.h"

enum class TransitionViolationType {
    IncorrectBusTransactionCount,
    IncorrectBusAction,
    IncorrectRequesterState,
    IncorrectRemoteState,
    IncorrectInvalidationList
};

struct TransitionViolation {
    TransitionViolationType type;
    std::size_t coreId;
    int address;
    std::string message;
};

class ProtocolTransitionChecker {
public:
    std::vector<TransitionViolation> checkTransition(
        const AddressSnapshot& before,
        const AddressSnapshot& after,
        const OperationRecord& record,
        const std::vector<BusTransaction>& transactions
    ) const;
};

#endif
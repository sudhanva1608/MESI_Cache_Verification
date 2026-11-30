#include "protocol_transition_checker.h"

namespace {

CoherenceAction expectedBusAction(
    MESIState state,
    Operation operation
) {
    if (operation == Operation::Read) {

        if (state == MESIState::Invalid) {
            return CoherenceAction::BusRd;
        }

        return CoherenceAction::None;
    }

    switch (state) {

        case MESIState::Modified:
        case MESIState::Exclusive:
            return CoherenceAction::None;

        case MESIState::Shared:
            return CoherenceAction::BusUpgr;

        case MESIState::Invalid:
            return CoherenceAction::BusRdX;
    }

    return CoherenceAction::None;
}
    MESIState findCoreState(
        const AddressSnapshot& snapshot,
        std::size_t coreId
    ) {
        for (const auto& line : snapshot.cacheLines) {

            if (line.coreId == coreId) {
                return line.state;
            }
        }

        return MESIState::Invalid;
    }
    MESIState expectedRequesterState(
    const AddressSnapshot& before,
    std::size_t coreId,
    Operation operation
    ) {
        MESIState previousState =
            findCoreState(before, coreId);

        if (operation == Operation::Write) {
            return MESIState::Modified;
        }

        if (previousState != MESIState::Invalid) {
            return previousState;
        }

        for (const auto& line : before.cacheLines) {

            if (line.coreId != coreId &&
                line.state != MESIState::Invalid) {

                return MESIState::Shared;
            }
        }

        return MESIState::Exclusive;
    }
    MESIState expectedRemoteState(
    MESIState previousState,
    CoherenceAction action
    ) {
        switch (action) {

            case CoherenceAction::None:
                return previousState;

            case CoherenceAction::BusRd:

                if (previousState == MESIState::Modified ||
                    previousState == MESIState::Exclusive) {

                    return MESIState::Shared;
                }

                return previousState;

            case CoherenceAction::BusRdX:
            case CoherenceAction::BusUpgr:
                return MESIState::Invalid;
        }

        return previousState;
    }

    std::set<std::size_t> expectedInvalidatedCores(
    const AddressSnapshot& before,
    std::size_t requesterCore,
    CoherenceAction action
    ) {
        std::set<std::size_t> invalidated;

        if (action != CoherenceAction::BusRdX &&
            action != CoherenceAction::BusUpgr) {

            return invalidated;
        }

        for (const auto& line : before.cacheLines) {

            if (line.coreId != requesterCore &&
                line.state != MESIState::Invalid) {

                invalidated.insert(line.coreId);
            }
        }

        return invalidated;
    }
}
std::vector<TransitionViolation>
ProtocolTransitionChecker::checkTransition(
    const AddressSnapshot& before,
    const AddressSnapshot& after,
    const OperationRecord& record,
    const std::vector<BusTransaction>& transactions
) const {

    std::vector<TransitionViolation> violations;

    const auto& operation = record.operation;

    MESIState previousState = findCoreState(
        before,
        operation.coreId
    );

    CoherenceAction expectedAction = expectedBusAction(
        previousState,
        operation.operation
    );

    std::size_t expectedCount =
        (expectedAction == CoherenceAction::None)
        ? 0u : 1u;

    // Validate transaction history boundaries.
    bool validRange =
        record.busTransactionsBefore <=
            record.busTransactionsAfter &&
        record.busTransactionsAfter <=
            transactions.size();

    if (!validRange) {

        violations.push_back({
            TransitionViolationType::
                IncorrectBusTransactionCount,
            operation.coreId,
            operation.address,
            "Invalid bus transaction history range."
        });

    } else {

        std::size_t actualCount =
            record.busTransactionsAfter -
            record.busTransactionsBefore;

        // TR-01: Bus transaction count
        if (actualCount != expectedCount) {

            violations.push_back({
                TransitionViolationType::
                    IncorrectBusTransactionCount,
                operation.coreId,
                operation.address,
                "Unexpected number of bus transactions."
            });
        }

        // TR-02: Bus action
        if (expectedCount == 1 && actualCount == 1) {

            CoherenceAction actualAction =
                transactions[
                    record.busTransactionsBefore
                ].action;

            if (actualAction != expectedAction) {

                violations.push_back({
                    TransitionViolationType::
                        IncorrectBusAction,
                    operation.coreId,
                    operation.address,
                    "Incorrect coherence bus action."
                });
            }
        }
    }

    // TR-03: Requester state
    MESIState expectedState = expectedRequesterState(
        before,
        operation.coreId,
        operation.operation
    );

    MESIState actualState = findCoreState(
        after,
        operation.coreId
    );

    if (actualState != expectedState) {

        violations.push_back({
            TransitionViolationType::
                IncorrectRequesterState,
            operation.coreId,
            operation.address,
            "Incorrect resulting requester state."
        });
    }
    // TR-04: Remote-core state verification

    std::set<std::size_t> observedCores;

    for (const auto& line : before.cacheLines) {
        observedCores.insert(line.coreId);
    }

    for (const auto& line : after.cacheLines) {
        observedCores.insert(line.coreId);
    }

    for (std::size_t coreId : observedCores) {

        if (coreId == operation.coreId) {
            continue;
        }

        MESIState remoteBefore =
            findCoreState(before, coreId);

        MESIState remoteAfter =
            findCoreState(after, coreId);

        MESIState expectedRemote =
            expectedRemoteState(
                remoteBefore,
                expectedAction
            );

        if (remoteAfter != expectedRemote) {

            violations.push_back({
                TransitionViolationType::
                    IncorrectRemoteState,
                coreId,
                operation.address,
                "Incorrect remote-core state transition."
            });
        }
    }
    
    // TR-05: Invalidation metadata verification
    if (validRange &&
        expectedCount == 1 &&
        record.busTransactionsAfter -
            record.busTransactionsBefore == 1) {

        const auto& transaction =
            transactions[record.busTransactionsBefore];

        auto expectedInvalidated =
            expectedInvalidatedCores(
                before,
                operation.coreId,
                expectedAction
            );

        std::set<std::size_t> actualInvalidated(
            transaction.invalidatedCores.begin(),
            transaction.invalidatedCores.end()
        );

        bool hasDuplicates =
            actualInvalidated.size() !=
            transaction.invalidatedCores.size();

        if (expectedInvalidated != actualInvalidated ||
            hasDuplicates) {

            violations.push_back({
                TransitionViolationType::
                    IncorrectInvalidationList,
                operation.coreId,
                operation.address,
                "Incorrect recorded invalidation list."
            });
        }
    }
    return violations;
}
#include "verified_executor.h"

#include <stdexcept>

VerifiedExecutor::VerifiedExecutor(
    CoherenceManager& manager,
    std::size_t coreCount,
    int initialMemoryValue,
    VerificationScope scope,
    bool enableCoverage
) : manager(manager),
    coreCount(coreCount),
    executor(manager),
    reference(initialMemoryValue),
    scope(scope),
    coverageEnabled(enableCoverage) {

    if (coreCount == 0) {
        throw std::invalid_argument(
            "Core count must be greater than zero"
        );
    }

    // Validate the supplied core count.
    manager.getCache(coreCount - 1);

    try {
        manager.getCache(coreCount);
    } catch (const std::out_of_range&) {
        return;
    }

    throw std::invalid_argument(
        "Core count does not match simulator"
    );
}

void VerifiedExecutor::execute(
    const MemoryOperation& operation
) {
    // Capture state before execution.
    AddressSnapshot before = captureSnapshot(
        manager,
        coreCount,
        operation.address
    );
    executor.execute(operation);

    trackedAddresses.insert(operation.address);

    const auto& record =
        executor.getOperationHistory().back();

    std::vector<DataViolation> dataViolations;

    // Reference model and read-result verification.
    if (operation.operation == Operation::Write) {

        reference.write(
            operation.address,
            operation.value
        );

    } else if (operation.operation == Operation::Read) {

        int expectedValue =
            reference.read(operation.address);

        if (!record.readResult.has_value()) {
            throw std::logic_error(
                "Completed read has no recorded result"
            );
        }

        int actualValue = record.readResult.value();

        if (expectedValue != actualValue) {

            dataViolations.push_back({
                operation.coreId,
                operation.address,
                expectedValue,
                actualValue,
                DataViolationType::ReadMismatch
            });
        }
    }

    // Capture state after execution.
    AddressSnapshot after = captureSnapshot(
        manager,
        coreCount,
        operation.address
    );

    // Optional functional coverage collection.
    // Uses actual snapshots and recorded transaction history.
    if (coverageEnabled) {

        // Missing cache lines represent Invalid state.
        auto getCoreState = [](
            const AddressSnapshot& snapshot,
            std::size_t coreId
        ) {
            for (const auto& line : snapshot.cacheLines) {
                if (line.coreId == coreId) {
                    return line.state;
                }
            }

            return MESIState::Invalid;
        };

        const MESIState requesterBefore =
            getCoreState(before, operation.coreId);

        const MESIState requesterAfter =
            getCoreState(after, operation.coreId);

        // C01-C03: operation, requester states and transition.
        coverageCollector.record(
            operation.operation,
            requesterBefore,
            requesterAfter
        );

        // C04 and C06: use the operation's recorded transaction range.
        const auto& transactions =
            manager.getTransactionHistory();

        const std::size_t first =
            record.busTransactionsBefore;

        const std::size_t last =
            record.busTransactionsAfter;

        if (first <= last && last <= transactions.size()) {

            const std::size_t transactionCount = last - first;

            if (transactionCount == 0) {

                coverageCollector.recordAction(
                    operation.operation,
                    requesterBefore,
                    CoherenceAction::None,
                    requesterAfter
                );

            } else if (transactionCount == 1) {

                coverageCollector.recordAction(
                    operation.operation,
                    requesterBefore,
                    transactions[first].action,
                    requesterAfter
                );

            } else {

                // Multiple transactions cannot be represented by
                // one unambiguous action observation.
                coverageCollector.recordInvalidActionObservation();
            }

        } else {

            // Invalid transaction-history boundaries.
            coverageCollector.recordInvalidActionObservation();
        }

        // C05: count actual remote cache-state changes.
        // Do not use invalidation metadata for this measurement.
        for (std::size_t core = 0; core < coreCount; ++core) {

            if (core == operation.coreId) {
                continue;
            }

            const MESIState remoteBefore =
                getCoreState(before, core);

            const MESIState remoteAfter =
                getCoreState(after, core);

            coverageCollector.recordRemoteTransition(
                remoteBefore,
                remoteAfter
            );
        }
    }

    // Verify protocol transitions.
    auto transitionViolations =
        transitionChecker.checkTransition(
            before,
            after,
            record,
            manager.getTransactionHistory()
        );

    // Structural and authoritative-data verification.
    std::vector<InvariantViolation> violations;

    auto verifySnapshot =
        [&](const AddressSnapshot& snapshot) {

        auto structuralViolations =
            checker.checkSnapshot(snapshot);

        auto stateViolations =
            dataChecker.checkSnapshot(
                snapshot,
                reference
            );

        violations.insert(
            violations.end(),
            structuralViolations.begin(),
            structuralViolations.end()
        );

        dataViolations.insert(
            dataViolations.end(),
            stateViolations.begin(),
            stateViolations.end()
        );
    };

    if (scope == VerificationScope::AccessedAddress) {

        verifySnapshot(after);

    } else {

        for (int address : trackedAddresses) {

            if (address == operation.address) {

                verifySnapshot(after);

            } else {

                verifySnapshot(
                    captureSnapshot(
                        manager,
                        coreCount,
                        address
                    )
                );
            }
        }
    }

    // Record all three categories of violations.
    verificationHistory.push_back({
        record.sequenceNumber,
        operation,
        violations,
        dataViolations,
        transitionViolations
    });
}

void VerifiedExecutor::executeWorkload(
    const std::vector<MemoryOperation>& workload
) {
    for (const auto& operation : workload) {
        execute(operation);
    }
}

const std::vector<VerificationRecord>&
VerifiedExecutor::getVerificationHistory() const {
    return verificationHistory;
}

const std::vector<OperationRecord>&
VerifiedExecutor::getOperationHistory() const {
    return executor.getOperationHistory();
}

std::size_t VerifiedExecutor::getViolationCount() const {

    std::size_t count = 0;

    for (const auto& record : verificationHistory) {
        count += record.violations.size();
        count += record.dataViolations.size();
        count += record.transitionViolations.size();
    }

    return count;
}

bool VerifiedExecutor::hasViolations() const {
    return getViolationCount() > 0;
}

const ReferenceModel&
VerifiedExecutor::getReferenceModel() const {
    return reference;
}

const CoverageMetrics&
VerifiedExecutor::getCoverageMetrics() const {
    return coverageCollector.getMetrics();
}
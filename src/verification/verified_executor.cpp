#include "verified_executor.h"

#include <stdexcept>

VerifiedExecutor::VerifiedExecutor(
    CoherenceManager& manager,
    std::size_t coreCount,
    int initialMemoryValue
) : manager(manager),
    coreCount(coreCount),
    executor(manager),
    reference(initialMemoryValue) {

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
    executor.execute(operation);

    const auto& record =
        executor.getOperationHistory().back();

    std::vector<DataViolation> dataViolations;

    // Step 1: Reference model and read-result verification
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

            dataViolations.push_back(DataViolation{
                operation.coreId,
                operation.address,
                expectedValue,
                actualValue,
                DataViolationType::ReadMismatch
            });
        }
    }

    // Step 2: Capture the simulator state once
    AddressSnapshot snapshot = captureSnapshot(
        manager,
        coreCount,
        operation.address
    );

    // Step 3: Verify structural invariants
    auto violations = checker.checkSnapshot(snapshot);

    // Step 4: Verify authoritative data
    auto stateViolations = dataChecker.checkSnapshot(
        snapshot,
        reference
    );

    // Step 5: Combine both categories of data violations
    dataViolations.insert(
        dataViolations.end(),
        stateViolations.begin(),
        stateViolations.end()
    );

    // Step 6: Store verification results
    verificationHistory.push_back({
        record.sequenceNumber,
        operation,
        violations,
        dataViolations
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
    }

    return count;
}

bool VerifiedExecutor::hasViolations() const {
    return getViolationCount() > 0;
}

#include "data_state_checker.h"

std::vector<DataViolation>
DataStateChecker::checkSnapshot(
    const AddressSnapshot& snapshot,
    const ReferenceModel& reference
) const {
    std::vector<DataViolation> violations;
    int expectedValue = reference.read(snapshot.address);
    int actualValue = snapshot.memoryValue;

    std::optional<std::size_t> ownerCore = std::nullopt;
    std::size_t modifiedCount = 0;

    for (const auto& line : snapshot.cacheLines) {
        if (line.state == MESIState::Modified) {
            ++modifiedCount;
            actualValue = line.data;
            ownerCore = line.coreId;
        }
    }
    // Multiple Modified owners: ambiguous authority.
    // INV-01 handles this illegal configuration.
    if (modifiedCount > 1) 
        return violations;

    if (actualValue != expectedValue) {
        violations.push_back({
            ownerCore,
            snapshot.address,
            expectedValue,
            actualValue,
            DataViolationType::AuthoritativeValueMismatch
        });
    }
    return violations;
}
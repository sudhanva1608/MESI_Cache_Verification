#include "invariant_checker.h"

std::vector<InvariantViolation>
InvariantChecker::checkAddress(
    const CoherenceManager& manager,
    std::size_t coreCount,
    int address
) const {
    AddressSnapshot snapshot;
    snapshot.address = address;
    snapshot.memoryValue = manager.readMemory(address);

    for (std::size_t i = 0; i < coreCount; ++i) {
        const CacheLine* line =
            manager.getCache(i).findLine(address);
        if (line == nullptr)
            continue;
        snapshot.cacheLines.push_back({
            i,
            line->state,
            line->data
        });
    }
    return checkSnapshot(captureSnapshot(manager, coreCount, address));
}


std::vector<InvariantViolation>
InvariantChecker::checkSnapshot(
    const AddressSnapshot& snapshot
) const {

    std::vector<InvariantViolation> violations;

    std::vector<std::size_t> validCores;
    std::vector<std::size_t> modifiedCores;
    std::vector<std::size_t> exclusiveCores;
    std::vector<std::size_t> sharedCores;
    std::vector<std::size_t> inconsistentCleanCores;

    int sharedData = 0;
    bool sharedDataFound = false;
    bool sharedMismatch = false;

    for (const auto& line : snapshot.cacheLines) {

        if (line.state == MESIState::Invalid) {
            continue;
        }

        validCores.push_back(line.coreId);

        switch (line.state) {

            case MESIState::Modified:
                modifiedCores.push_back(line.coreId);
                break;

            case MESIState::Exclusive:
                exclusiveCores.push_back(line.coreId);
                break;

            case MESIState::Shared:
                sharedCores.push_back(line.coreId);

                if (!sharedDataFound) {
                    sharedData = line.data;
                    sharedDataFound = true;
                } else if (line.data != sharedData) {
                    sharedMismatch = true;
                }

                break;

            case MESIState::Invalid:
                break;
        }

        if ((line.state == MESIState::Exclusive ||
             line.state == MESIState::Shared) &&
            line.data != snapshot.memoryValue) {

            inconsistentCleanCores.push_back(line.coreId);
        }
    }

    // INV-01: Modified exclusivity
    if (!modifiedCores.empty() &&
        validCores.size() > 1) {

        violations.push_back({
            InvariantType::ModifiedExclusivity,
            snapshot.address,
            validCores,
            "Modified owner coexists with another valid copy."
        });
    }

    // INV-02: Exclusive ownership
    if (!exclusiveCores.empty() &&
        validCores.size() > 1) {

        violations.push_back({
            InvariantType::ExclusiveOwnership,
            snapshot.address,
            validCores,
            "Exclusive owner coexists with another valid copy."
        });
    }

    // INV-03: Shared data consistency
    if (sharedMismatch) {

        violations.push_back({
            InvariantType::SharedDataConsistency,
            snapshot.address,
            sharedCores,
            "Shared copies contain different values."
        });
    }

    // INV-04: Clean data consistency
    if (!inconsistentCleanCores.empty()) {

        violations.push_back({
            InvariantType::CleanDataConsistency,
            snapshot.address,
            inconsistentCleanCores,
            "Clean cache data differs from main memory."
        });
    }

    return violations;
}
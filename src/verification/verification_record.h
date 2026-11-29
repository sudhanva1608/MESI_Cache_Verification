#ifndef VERIFICATION_RECORD_H
#define VERIFICATION_RECORD_H

#include <cstddef>
#include <vector>

#include "invariant_checker.h"
#include "../simulator/memory_operation.h"

struct DataViolation {
    std::size_t coreId;
    int address;
    int expectedValue;
    int actualValue;
};

struct VerificationRecord {
    std::size_t sequenceNumber;
    MemoryOperation operation;
    std::vector<InvariantViolation> violations;
    std::vector<DataViolation> dataViolations;

    bool passed() const {
        return violations.empty() &&
               dataViolations.empty();
    }
};

#endif
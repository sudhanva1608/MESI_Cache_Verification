#ifndef VERIFICATION_RECORD_H
#define VERIFICATION_RECORD_H

#include <cstddef>
#include <vector>

#include "invariant_checker.h"
#include "../simulator/memory_operation.h"

struct VerificationRecord {

    std::size_t sequenceNumber;

    MemoryOperation operation;

    std::vector<InvariantViolation> violations;

    bool passed() const {
        return violations.empty();
    }
};

#endif

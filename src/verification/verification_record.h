#ifndef VERIFICATION_RECORD_H
#define VERIFICATION_RECORD_H

#include <cstddef>
#include <vector>
#include <optional>

#include "invariant_checker.h"
#include "protocol_transition_checker.h"
#include "../simulator/memory_operation.h"

enum class DataViolationType{
    ReadMismatch,
    AuthoritativeValueMismatch
};

struct DataViolation {
    std::optional<std::size_t> coreId;
    int address;
    int expectedValue;
    int actualValue;

    DataViolationType type = DataViolationType::ReadMismatch;
};

struct VerificationRecord {
    std::size_t sequenceNumber;
    MemoryOperation operation;
    std::vector<InvariantViolation> violations;
    std::vector<DataViolation> dataViolations;
    std::vector<TransitionViolation> transitionViolations;

    bool passed() const {
        return violations.empty() &&
               dataViolations.empty() &&
                transitionViolations.empty();
    }
};

#endif
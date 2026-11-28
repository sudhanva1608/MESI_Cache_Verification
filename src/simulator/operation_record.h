#ifndef OPERATION_RECORD_H
#define OPERATION_RECORD_H

#include <cstddef>
#include <optional>
#include "memory_operation.h"

struct OperationRecord {
    std::size_t sequenceNumber;
    MemoryOperation operation;
    std::optional<int> readResult;
    std::size_t busTransactionsBefore;
    std::size_t busTransactionsAfter;
};

#endif

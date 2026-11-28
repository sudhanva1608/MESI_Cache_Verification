#include "workload_executor.h"

#include <stdexcept>

WorkloadExecutor::WorkloadExecutor(
    CoherenceManager& manager
) : manager(manager) {
}

void WorkloadExecutor::execute(
    const MemoryOperation& operation
) {
    std::size_t busTransactionsBefore =
        manager.getTransactionHistory().size();

    std::optional<int> readResult;

    switch (operation.operation) {

        case Operation::Read:
            readResult = manager.read(
                operation.coreId,
                operation.address
            );
            break;

        case Operation::Write:
            manager.write(
                operation.coreId,
                operation.address,
                operation.value
            );
            break;

        default:
            throw std::invalid_argument(
                "Invalid memory operation"
            );
    }

    std::size_t busTransactionsAfter =
        manager.getTransactionHistory().size();

    operationHistory.push_back({
        nextSequenceNumber++,
        operation,
        readResult,
        busTransactionsBefore,
        busTransactionsAfter
    });
}

void WorkloadExecutor::executeWorkload(
    const std::vector<MemoryOperation>& workload
) {
    for (const auto& operation : workload) {
        execute(operation);
    }
}

const std::vector<OperationRecord>&
WorkloadExecutor::getOperationHistory() const {
    return operationHistory;
}

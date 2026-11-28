#ifndef WORKLOAD_EXECUTOR_H
#define WORKLOAD_EXECUTOR_H

#include <vector>
#include "memory_operation.h"
#include "operation_record.h"
#include "../coherence/coherence_manager.h"

class WorkloadExecutor {
private:
    CoherenceManager& manager;

    std::vector<OperationRecord> operationHistory;

    std::size_t nextSequenceNumber = 1;

public:
    explicit WorkloadExecutor(CoherenceManager& manager);

    void execute(const MemoryOperation& operation);

    void executeWorkload(
        const std::vector<MemoryOperation>& workload
    );

    const std::vector<OperationRecord>&
        getOperationHistory() const;
};

#endif

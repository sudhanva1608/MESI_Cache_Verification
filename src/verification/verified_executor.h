#ifndef VERIFIED_EXECUTOR_H
#define VERIFIED_EXECUTOR_H

#include <cstddef>
#include <vector>
#include <set>

#include "invariant_checker.h"
#include "reference_model.h"
#include "verification_record.h"
#include "../simulator/workload_executor.h"
#include "data_state_checker.h"
#include "protocol_transition_checker.h"
#include "../coverage/coverage_collector.h"

enum class VerificationScope {
    AccessedAddress,
    AllTrackedAddresses
};

class VerifiedExecutor {
private:
    CoherenceManager& manager;
    std::size_t coreCount;
    WorkloadExecutor executor;
    InvariantChecker checker;
    ReferenceModel reference;
    DataStateChecker dataChecker;
    std::vector<VerificationRecord> verificationHistory;
    VerificationScope scope;
    std::set<int> trackedAddresses{0};
    ProtocolTransitionChecker transitionChecker;
    CoverageCollector coverageCollector;
    bool coverageEnabled;

public:
    VerifiedExecutor(
        CoherenceManager& manager,
        std::size_t coreCount,
        int initialMemoryValue = 0,
        VerificationScope scope =
            VerificationScope::AccessedAddress,
        bool enableCoverage = false
    );

    void execute(
        const MemoryOperation& operation
    );

    void executeWorkload(
        const std::vector<MemoryOperation>& workload
    );

    const std::vector<VerificationRecord>&
        getVerificationHistory() const;

    const std::vector<OperationRecord>&
        getOperationHistory() const;

    const CoverageMetrics& getCoverageMetrics() const;
    
    std::size_t getViolationCount() const;

    bool hasViolations() const;

    const ReferenceModel& getReferenceModel() const;
};

#endif

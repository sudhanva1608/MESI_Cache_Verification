#ifndef INVARIANT_CHECKER_H
#define INVARIANT_CHECKER_H

#include<cstddef>
#include<string>
#include<vector>

#include "cache_snapshot.h"
#include "../coherence/coherence_manager.h"

enum class InvariantType{
    ModifiedExclusivity,
    ExclusiveOwnership,
    SharedDataConsistency,
    CleanDataConsistency
};

struct InvariantViolation{
    InvariantType type;
    int address;
    std::vector<std::size_t> coreIds;
    std::string message;
};

class InvariantChecker{
    public:
        std::vector<InvariantViolation> checkAddress(
            const CoherenceManager& coherenceManager, std::size_t coreCount, int address
        ) const;
        std::vector<InvariantViolation> checkSnapshot(
            const AddressSnapshot& snapshot
        ) const;
};

#endif 
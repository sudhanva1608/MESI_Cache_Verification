#ifndef DATA_STATE_CHECKER_H
#define DATA_STATE_CHECKER_H

#include <vector>

#include "cache_snapshot.h"
#include "reference_model.h"
#include "verification_record.h"

class DataStateChecker {
public:
    std::vector<DataViolation> checkSnapshot(
        const AddressSnapshot& snapshot,
        const ReferenceModel& reference
    ) const;
};

#endif
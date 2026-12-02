#ifndef STATE_SIGNATURE_H
#define STATE_SIGNATURE_H

#include <cstddef>
#include <vector>
#include <set>
#include <string>

#include "reference_model.h"

class CoherenceManager;

class StateSignature {
public:

    static std::string generate(
        const CoherenceManager& manager,

        const ReferenceModel& reference,

        const std::set<int>& addresses,

        const std::vector<std::size_t>& positions
    );
};

#endif
#ifndef COHERENCE_STATISTICS_H
#define COHERENCE_STATISTICS_H

#include <cstddef>

struct CoherenceStatistics {

    std::size_t busRdCount = 0;
    std::size_t busRdXCount = 0;
    std::size_t busUpgrCount = 0;

    std::size_t invalidationCount = 0;
    std::size_t writebackCount = 0;

    std::size_t totalBusTransactions() const {
        return busRdCount +
               busRdXCount +
               busUpgrCount;
    }
};

#endif

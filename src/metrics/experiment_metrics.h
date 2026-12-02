#ifndef EXPERIMENT_METRICS_H
#define EXPERIMENT_METRICS_H

#include <cstddef>
#include <vector>
#include "../cache/cache_statistics.h"
#include "../coherence/coherence_statistics.h"

struct ExperimentMetrics {

    std::size_t coreCount = 0;
    CacheStatistics cacheStatistics;
    CoherenceStatistics coherenceStatistics;
    std::vector<CacheStatistics> perCoreStatistics;
   double busTransactionsPerAccess() const {

    if (cacheStatistics.totalAccesses() == 0) {
        return 0.0;
    }

    return static_cast<double>(
        coherenceStatistics.totalBusTransactions()
    ) / cacheStatistics.totalAccesses();
}
double invalidationsPerTransaction() const {

    if (coherenceStatistics.totalBusTransactions() == 0) {
        return 0.0;
    }

    return static_cast<double>(
        coherenceStatistics.invalidationCount
    ) / coherenceStatistics.totalBusTransactions();
}
double writebacksPerTransaction() const {
	if(coherenceStatistics.totalBusTransactions()==0){
          return 0.0;
       }
       return static_cast<double>(
        coherenceStatistics.writebackCount
    ) / coherenceStatistics.totalBusTransactions();
}
};

#endif

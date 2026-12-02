#include "metrics_collector.h"

ExperimentMetrics MetricsCollector::collect(
    const CoherenceManager& manager
) {
    ExperimentMetrics metrics;

    metrics.coreCount = manager.getCoreCount();

    metrics.cacheStatistics =
        manager.getTotalStatistics();

    metrics.coherenceStatistics =
        manager.getCoherenceStatistics();

    for (std::size_t i = 0; i < metrics.coreCount; i++) {

        metrics.perCoreStatistics.push_back(
            manager.getCoreStatistics(i)
        );

    }

    return metrics;
}

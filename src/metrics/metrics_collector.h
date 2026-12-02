#ifndef METRICS_COLLECTOR_H
#define METRICS_COLLECTOR_H

#include "experiment_metrics.h"
#include "../coherence/coherence_manager.h"

class MetricsCollector {
public:

    static ExperimentMetrics collect(
        const CoherenceManager& manager
    );

};

#endif

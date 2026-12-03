#ifndef EXPERIMENT_RUNNER_H
#define EXPERIMENT_RUNNER_H

#include "experiment_configuration.h"
#include "../metrics/experiment_metrics.h"

class ExperimentRunner {
public:

    static ExperimentMetrics run(
        const ExperimentConfiguration& config
    );
};

#endif

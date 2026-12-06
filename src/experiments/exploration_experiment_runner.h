#ifndef EXPLORATION_EXPERIMENT_RUNNER_H
#define EXPLORATION_EXPERIMENT_RUNNER_H

#include "exploration_experiment_configuration.h"
#include "../metrics/exploration_metrics.h"

struct ExplorationExperimentResult {

    ExplorationMetrics metrics;
};

class ExplorationExperimentRunner {

public:

    static ExplorationExperimentResult run(
        const ExplorationExperimentConfiguration& config
    );
};

#endif
#ifndef VERIFICATION_OVERHEAD_RUNNER_H
#define VERIFICATION_OVERHEAD_RUNNER_H

#include "experiment_configuration.h"
#include "../metrics/verification_overhead_metrics.h"

#include <cstddef>

class VerificationOverheadRunner {

public:

    static VerificationOverheadMetrics run(
        const ExperimentConfiguration& config,
        std::size_t repetition = 0
    );
};

#endif

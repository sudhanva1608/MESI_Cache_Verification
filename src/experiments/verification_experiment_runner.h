#ifndef VERIFICATION_EXPERIMENT_RUNNER_H
#define VERIFICATION_EXPERIMENT_RUNNER_H

#include "experiment_configuration.h"
#include "../metrics/experiment_metrics.h"
#include "../metrics/verification_metrics.h"
#include "../verification/verified_executor.h"

struct VerificationExperimentResult {

    ExperimentMetrics performanceMetrics;

    VerificationMetrics verificationMetrics;
};

class VerificationExperimentRunner {

public:

    static VerificationExperimentResult run(
        const ExperimentConfiguration& config,
        VerificationScope scope =
            VerificationScope::AllTrackedAddresses
    );
};

#endif

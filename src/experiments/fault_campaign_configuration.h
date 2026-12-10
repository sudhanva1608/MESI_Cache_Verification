#ifndef FAULT_CAMPAIGN_CONFIGURATION_H
#define FAULT_CAMPAIGN_CONFIGURATION_H

#include "experiment_configuration.h"
#include "../faults/fault_configuration.h"
#include "../verification/verified_executor.h"

struct FaultCampaignConfiguration {
    ExperimentConfiguration experiment;
    FaultConfiguration fault;

    VerificationScope scope =
        VerificationScope::AllTrackedAddresses;
};

#endif

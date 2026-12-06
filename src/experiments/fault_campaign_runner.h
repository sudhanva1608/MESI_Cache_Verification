#ifndef FAULT_CAMPAIGN_RUNNER_H
#define FAULT_CAMPAIGN_RUNNER_H

#include "fault_campaign_configuration.h"
#include "../metrics/fault_campaign_metrics.h"

struct FaultCampaignResult {
    FaultCampaignMetrics metrics;
};

class FaultCampaignRunner {
public:
    static FaultCampaignResult run(
        const FaultCampaignConfiguration& config
    );
};

#endif
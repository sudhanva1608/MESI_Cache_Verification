#ifndef FAULT_CAMPAIGN_METRICS_H
#define FAULT_CAMPAIGN_METRICS_H

#include <cstddef>
#include <optional>
#include <array>

#include "checker_ablation_metrics.h"
#include "../verification/checker_mask.h"

struct FaultCampaignMetrics {

    // Execution metrics.
    std::size_t totalOperations = 0;

    // Fault activation metrics.
    std::size_t faultActivations = 0;
    std::size_t activatingOperations = 0;

    // Verification metrics.
    std::size_t failedOperations = 0;

    std::size_t invariantViolations = 0;
    std::size_t dataViolations = 0;
    std::size_t transitionViolations = 0;

    // Operations flagged by individual checkers.
    std::size_t invariantDetectionOperations = 0;
    std::size_t dataDetectionOperations = 0;
    std::size_t transitionDetectionOperations = 0;

    // Fault timing metrics.
    std::optional<std::size_t> firstActivationOperation;
    std::optional<std::size_t> firstDetectionOperation;

    // Fault-free control metrics.
    std::size_t baselineFailedOperations = 0;

    // Checker ablation metrics.
    std::array<CheckerAblationMetrics, 8> ablationMetrics{};

    bool wasActivated() const {
        return faultActivations > 0;
    }

    bool wasDetected() const {
        return failedOperations > 0;
    }

    bool baselinePassed() const {
        return baselineFailedOperations == 0;
    }

    bool activatedAndDetected() const {
        return wasActivated() &&
               wasDetected() &&
               baselinePassed() &&
               firstActivationOperation.has_value() &&
               firstDetectionOperation.has_value() &&
               firstDetectionOperation.value() >=
                   firstActivationOperation.value();
    }

    std::size_t totalViolations() const {
        return invariantViolations +
               dataViolations +
               transitionViolations;
    }

    std::optional<std::size_t>
    detectionLatency() const {

        if (!activatedAndDetected()) {
            return std::nullopt;
        }

        return firstDetectionOperation.value() -
               firstActivationOperation.value();
    }
};

#endif
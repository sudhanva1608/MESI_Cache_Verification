#ifndef CHECKER_ABLATION_METRICS_H
#define CHECKER_ABLATION_METRICS_H

#include <cstddef>
#include <optional>

struct CheckerAblationMetrics {

    std::size_t failedOperations = 0;

    std::optional<std::size_t> firstDetectionOperation;

    bool wasDetected() const {
        return failedOperations > 0;
    }

    void recordDetection(std::size_t operationIndex) {

        ++failedOperations;

        if (!firstDetectionOperation.has_value()) {
            firstDetectionOperation = operationIndex;
        }
    }

    std::optional<std::size_t> detectionLatency(
        std::optional<std::size_t> firstActivation
    ) const {

        if (!firstActivation.has_value() ||
            !firstDetectionOperation.has_value()) {
            return std::nullopt;
        }

        if (firstDetectionOperation.value() <
            firstActivation.value()) {
            return std::nullopt;
        }

        return firstDetectionOperation.value() -
               firstActivation.value();
    }
};

#endif
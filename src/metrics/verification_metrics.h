#ifndef VERIFICATION_METRICS_H
#define VERIFICATION_METRICS_H

#include <cstddef>

struct VerificationMetrics {

    std::size_t totalOperations = 0;

    std::size_t verifiedOperations = 0;

    std::size_t passedOperations = 0;

    std::size_t failedOperations = 0;

    std::size_t invariantViolations = 0;

    std::size_t dataViolations = 0;

    std::size_t transitionViolations = 0;

    std::size_t totalViolations() const {

        return invariantViolations
             + dataViolations
             + transitionViolations;
    }

    double passRate() const {

        if (verifiedOperations == 0) {
            return 0.0;
        }

        return static_cast<double>(
            passedOperations
        ) / verifiedOperations;
    }
};

#endif

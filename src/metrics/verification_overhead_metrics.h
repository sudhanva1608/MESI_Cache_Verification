#ifndef VERIFICATION_OVERHEAD_METRICS_H
#define VERIFICATION_OVERHEAD_METRICS_H

#include <cstddef>

struct ExecutionTimingMetrics {

    std::size_t totalOperations = 0;

    double executionTimeMs = 0.0;

    std::size_t totalViolations = 0;

    double throughput() const {

        if (executionTimeMs <= 0.0)
            return 0.0;

        return totalOperations * 1000.0
               / executionTimeMs;
    }
};

struct VerificationOverheadMetrics {

    ExecutionTimingMetrics baseline;

    ExecutionTimingMetrics accessedAddress;

    ExecutionTimingMetrics allTrackedAddresses;
};

#endif

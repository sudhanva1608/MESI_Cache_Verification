#ifndef COVERAGE_REPORTER_H
#define COVERAGE_REPORTER_H

#include <iosfwd>

#include "../metrics/coverage_metrics.h"

void printCoverageReport(
    const CoverageMetrics& metrics,
    std::ostream& output
);

#endif
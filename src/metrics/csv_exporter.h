#ifndef CSV_EXPORTER_H
#define CSV_EXPORTER_H

#include <ostream>

#include "experiment_metrics.h"
#include "../experiments/experiment_configuration.h"

class CSVExporter {
public:

    static void writeHeader(
        std::ostream& output
    );

    static void writeRow(
        std::ostream& output,
        const ExperimentConfiguration& config,
        const ExperimentMetrics& metrics
    );
};

#endif

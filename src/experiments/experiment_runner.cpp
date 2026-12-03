#include "experiment_runner.h"

#include "../coherence/coherence_manager.h"
#include "../simulator/workload_generator.h"
#include "../simulator/execution_scheduler.h"
#include "../simulator/workload_executor.h"
#include "../metrics/metrics_collector.h"

ExperimentMetrics ExperimentRunner::run(
    const ExperimentConfiguration& config
) {

    CoherenceManager manager(config.coreCount);

    WorkloadGenerator generator(config.workloadSeed);

    auto workload = generator.generate(
        config.coreCount,
        config.operationCount,
        config.addresses,
        config.workload
    );

    ExecutionScheduler scheduler(
        config.schedulingSeed
    );

    auto scheduledWorkload = scheduler.schedule(
        workload,
        config.coreCount,
        config.schedulingPolicy
    );

    WorkloadExecutor executor(manager);

    executor.executeWorkload(scheduledWorkload);

    return MetricsCollector::collect(manager);
}

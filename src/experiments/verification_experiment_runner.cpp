#include "verification_experiment_runner.h"

#include "../coherence/coherence_manager.h"
#include "../metrics/metrics_collector.h"
#include "../simulator/execution_scheduler.h"
#include "../simulator/workload_generator.h"

VerificationExperimentResult
VerificationExperimentRunner::run(const ExperimentConfiguration &config,
                                  VerificationScope scope) {

  CoherenceManager manager(config.coreCount);

  WorkloadGenerator generator(config.workloadSeed);

  auto workload = generator.generate(config.coreCount, config.operationCount,
                                     config.addresses, config.workload);

  ExecutionScheduler scheduler(config.schedulingSeed);

  auto scheduledWorkload =
      scheduler.schedule(workload, config.coreCount, config.schedulingPolicy);

  VerifiedExecutor executor(manager, config.coreCount, 0, scope);

  executor.executeWorkload(scheduledWorkload);

  VerificationExperimentResult result;

  result.performanceMetrics = MetricsCollector::collect(manager);

  auto &metrics = result.verificationMetrics;

  const auto &history = executor.getVerificationHistory();

  metrics.totalOperations = executor.getOperationHistory().size();

  metrics.verifiedOperations = history.size();

  for (const auto &record : history) {

    if (record.passed()) {
      ++metrics.passedOperations;
    } else {
      ++metrics.failedOperations;
    }

    metrics.invariantViolations += record.violations.size();

    metrics.dataViolations += record.dataViolations.size();

    metrics.transitionViolations += record.transitionViolations.size();
  }

  return result;
}

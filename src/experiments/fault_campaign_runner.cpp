#include "fault_campaign_runner.h"

#include "../coherence/coherence_manager.h"
#include "../verification/verified_executor.h"
#include "../simulator/workload_generator.h"
#include "../simulator/execution_scheduler.h"

FaultCampaignResult FaultCampaignRunner::run(
    const FaultCampaignConfiguration& config
) {
    FaultCampaignResult result;

    auto& metrics = result.metrics;
    const auto& experiment = config.experiment;

    // Generate workload once.
    WorkloadGenerator generator(
        experiment.workloadSeed
    );

    auto workload = generator.generate(
        experiment.coreCount,
        experiment.operationCount,
        experiment.addresses,
        experiment.workload
    );

    // Schedule workload once.
    ExecutionScheduler scheduler(
        experiment.schedulingSeed
    );

    auto scheduledWorkload = scheduler.schedule(
        workload,
        experiment.coreCount,
        experiment.schedulingPolicy
    );

    // Execute fault-free control.
    {
        CoherenceManager baselineManager(
            experiment.coreCount, 0
        );

        VerifiedExecutor baselineExecutor(
            baselineManager,
            experiment.coreCount,
            0,
            VerificationScope::AllTrackedAddresses
        );

        for (const auto& operation : scheduledWorkload) {

            baselineExecutor.execute(operation);

            const auto& record =
                baselineExecutor
                    .getVerificationHistory().back();

            if (!record.passed()) {
                ++metrics.baselineFailedOperations;
            }
        }
    }

    // Create independent fault-enabled simulator.
    CoherenceManager faultyManager(
        experiment.coreCount,
        0,
        config.fault
    );

    VerifiedExecutor faultyExecutor(
        faultyManager,
        experiment.coreCount,
        0,
        VerificationScope::AllTrackedAddresses
    );

    // Execute and monitor every memory operation.
    for (const auto& operation : scheduledWorkload) {

        ++metrics.totalOperations;

        std::size_t activationsBefore =
            faultyManager.getFaultActivationCount();

        faultyExecutor.execute(operation);

        std::size_t activationsAfter =
            faultyManager.getFaultActivationCount();

        // Record fault activation.
        if (activationsAfter > activationsBefore) {

            metrics.faultActivations +=
                activationsAfter - activationsBefore;

            ++metrics.activatingOperations;

            if (!metrics.firstActivationOperation.has_value()) {
                metrics.firstActivationOperation =
                    metrics.totalOperations;
            }
        }

        const auto& record =
            faultyExecutor
                .getVerificationHistory().back();

        // Record failed operations.
        if (!record.passed()) {

            ++metrics.failedOperations;

            if (!metrics.firstDetectionOperation.has_value()) {
                metrics.firstDetectionOperation =
                    metrics.totalOperations;
            }
        }

        // Count individual violations.
        metrics.invariantViolations +=
            record.violations.size();

        metrics.dataViolations +=
            record.dataViolations.size();

        metrics.transitionViolations +=
            record.transitionViolations.size();

        // Record checker-specific detection operations.
        if (!record.violations.empty()) {
            ++metrics.invariantDetectionOperations;
        }

        if (!record.dataViolations.empty()) {
            ++metrics.dataDetectionOperations;
        }

        if (!record.transitionViolations.empty()) {
            ++metrics.transitionDetectionOperations;
        }

        // Construct the detection mask for this operation.
        CheckerMask detectedMask = CheckerMasks::None;

        if (!record.violations.empty()) {
            detectedMask |= CheckerMasks::Invariant;
        }

        if (!record.dataViolations.empty()) {
            detectedMask |= CheckerMasks::Data;
        }

        if (!record.transitionViolations.empty()) {
            detectedMask |= CheckerMasks::Transition;
        }

        // Evaluate all seven non-empty checker combinations.
        for (CheckerMask enabledMask = 1;
             enabledMask <= CheckerMasks::All;
             ++enabledMask) {

            if (hasDetection(detectedMask, enabledMask)) {

                metrics.ablationMetrics[enabledMask]
                    .recordDetection(metrics.totalOperations);
            }
        }
    }

    return result;
}
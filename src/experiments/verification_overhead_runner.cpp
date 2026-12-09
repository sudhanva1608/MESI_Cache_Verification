#include "verification_overhead_runner.h"

#include "../coherence/coherence_manager.h"
#include "../simulator/workload_generator.h"
#include "../simulator/execution_scheduler.h"
#include "../simulator/workload_executor.h"
#include "../verification/verified_executor.h"

#include <chrono>
#include <array>

VerificationOverheadMetrics VerificationOverheadRunner::run(
    const ExperimentConfiguration& config,
    std::size_t repetition
) {

    WorkloadGenerator generator(config.workloadSeed);

    auto workload = generator.generate(
        config.coreCount,
        config.operationCount,
        config.addresses,
        config.workload
    );

    ExecutionScheduler scheduler(config.schedulingSeed);

    auto scheduledWorkload = scheduler.schedule(
        workload,
        config.coreCount,
        config.schedulingPolicy
    );

    VerificationOverheadMetrics result;

    using Clock = std::chrono::steady_clock;

    auto runBaseline = [&]() {

        CoherenceManager manager(config.coreCount);
        WorkloadExecutor executor(manager);

        auto start = Clock::now();

        executor.executeWorkload(scheduledWorkload);

        auto end = Clock::now();

        result.baseline.executionTimeMs =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        result.baseline.totalOperations =
            executor.getOperationHistory().size();
    };

    auto runVerified = [&](
        VerificationScope scope,
        ExecutionTimingMetrics& metrics
    ) {

        CoherenceManager manager(config.coreCount);

        VerifiedExecutor executor(
            manager,
            config.coreCount,
            0,
            scope
        );

        auto start = Clock::now();

        executor.executeWorkload(scheduledWorkload);

        auto end = Clock::now();

        metrics.executionTimeMs =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        metrics.totalOperations =
            executor.getOperationHistory().size();

        metrics.totalViolations =
            executor.getViolationCount();
    };

    const std::array<std::array<int, 3>, 6> orders = {{
        {0, 1, 2},
        {0, 2, 1},
        {1, 0, 2},
        {1, 2, 0},
        {2, 0, 1},
        {2, 1, 0}
    }};

    const auto& order =
        orders[repetition % orders.size()];

    for (int mode : order) {

        switch (mode) {

            case 0:
                runBaseline();
                break;

            case 1:
                runVerified(
                    VerificationScope::AccessedAddress,
                    result.accessedAddress
                );
                break;

            case 2:
                runVerified(
                    VerificationScope::AllTrackedAddresses,
                    result.allTrackedAddresses
                );
                break;
        }
    }

    return result;
}

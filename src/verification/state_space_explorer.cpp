#include "state_space_explorer.h"
#include "verified_executor.h"
#include "../coherence/coherence_manager.h"

#include <limits>

ExplorationResult StateSpaceExplorer::explore(
    const std::vector<MemoryOperation>& workload,
    std::size_t coreCount,
    int initialMemoryValue,
    std::size_t maxSchedules
) const {

    ExplorationResult result;

    // 1. Determine enumeration limit.
    std::size_t enumerationLimit = maxSchedules;

    if (maxSchedules <
        std::numeric_limits<std::size_t>::max()) {
        ++enumerationLimit;
    }

    // 2. Generate legal schedules.
    auto schedules = scheduleExplorer.enumerate(
        workload,
        coreCount,
        enumerationLimit
    );

    // 3. Check whether exploration is truncated.
    if (schedules.size() > maxSchedules) {
        result.truncated = true;
        schedules.pop_back();
    }

    // 4. Explore every generated schedule.
    for (std::size_t i = 0;
         i < schedules.size(); ++i) {
        CoherenceManager manager(
            coreCount,
            initialMemoryValue
        );
        VerifiedExecutor verifier(
            manager,
            coreCount,
            initialMemoryValue,
            VerificationScope::AllTrackedAddresses
        );
        verifier.executeWorkload(schedules[i]);
        // 5. Update exploration statistics.
       ++result.schedulesExplored;
        // 6. Update exploration statistics.
        std::vector<MemoryOperation> prefix;

        bool scheduleFailed = false;

        for (const auto& operation : schedules[i]) {

            prefix.push_back(operation);

            verifier.execute(operation);

            ++result.operationsExecuted;

            const auto& record =
                verifier.getVerificationHistory().back();

            if (!record.passed()) {

                scheduleFailed = true;

                result.counterexamples.push_back({
                    i,
                    prefix,
                    record
                });

                break;
            }
        }

        if (scheduleFailed) {

            ++result.schedulesFailed;

        } else {

            ++result.schedulesPassed;
        }
    }

    return result;
}
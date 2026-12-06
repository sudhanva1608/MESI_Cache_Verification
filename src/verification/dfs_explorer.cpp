#include "dfs_explorer.h"
#include "state_signature.h"
#include "verified_executor.h"
#include "../coherence/coherence_manager.h"

#include <set>
#include <unordered_set>
#include <stdexcept>
#include <algorithm>

void DFSExplorer::dfs(
    const std::vector<std::vector<MemoryOperation>>& coreOperations,
    std::vector<std::size_t>& positions,
    std::vector<MemoryOperation>& prefix,
    const std::set<int>& addresses,
    std::unordered_set<std::string>& visitedStates,
    DFSExplorationResult& result,
    int initialMemoryValue,
    std::size_t maxStates
) const {

    // 1. Check exploration budget
    if (result.statesVisited >= maxStates) {
        result.truncated = true;
        return;
    }

    // 2. Update exploration statistics
    ++result.statesVisited;

    result.maximumDepth = std::max(
        result.maximumDepth,
        prefix.size()
    );
    std::string signature;

    {
        // 3. Reconstruct the simulator
        CoherenceManager manager(
            coreOperations.size(),
            initialMemoryValue
        );

        VerifiedExecutor executor(
            manager,
            coreOperations.size(),
            initialMemoryValue,
            VerificationScope::AllTrackedAddresses
        );
        // 4. Replay and verify the current prefix
        std::size_t executed = 0;

        for (const auto& operation : prefix) {

            executor.execute(operation);

            ++executed;
            ++result.operationsExecuted;

            const auto& record =
                executor.getVerificationHistory().back();

            // 5. Record verification failures
            if (!record.passed()) {

                ++result.failedStates;

                result.counterexamples.push_back({
                    result.statesVisited - 1,
                    std::vector<MemoryOperation>(
                        prefix.begin(),
                        prefix.begin() + executed
                    ),
                    record
                });

                return;
            }
        }

        // 6. Generate canonical state signature
        signature = StateSignature::generate(
            manager,
            executor.getReferenceModel(),
            addresses,
            positions
        );

        // 7. Detect duplicate states
        if (!visitedStates.insert(signature).second) {
            ++result.duplicateStates;
            return;
        }

        ++result.uniqueStates;

    } // Simulator and executor destroyed here

    // 8. Check whether all operations are completed
    bool terminal = true;

    for (std::size_t coreId = 0;
         coreId < coreOperations.size();
         ++coreId) {

        if (positions[coreId] <
            coreOperations[coreId].size()) {

            terminal = false;
            break;
        }
    }

    if (terminal) {
        ++result.terminalStates;
        result.terminalSignatures.insert(signature);
        return;
    }

    // 9. Explore every legal next operation
    for (std::size_t coreId = 0;
         coreId < coreOperations.size();
         ++coreId) {

        if (positions[coreId] >=
            coreOperations[coreId].size()) {
            continue;
        }

        const auto& operation =
            coreOperations[coreId][positions[coreId]];

        // Make a choice
        prefix.push_back(operation);
        ++positions[coreId];

        // Explore the resulting state
        dfs(
            coreOperations,
            positions,
            prefix,
            addresses,
            visitedStates,
            result,
            initialMemoryValue,
            maxStates
        );

        // 10. Backtrack
        --positions[coreId];
        prefix.pop_back();

        if (result.truncated) {
            return;
        }
    }
}
DFSExplorationResult DFSExplorer::explore(
    const std::vector<MemoryOperation>& workload,
    std::size_t coreCount,
    int initialMemoryValue,
    std::size_t maxStates
) const {

    if (coreCount == 0) {
        throw std::invalid_argument(
            "Core count must be greater than zero"
        );
    }

    DFSExplorationResult result;
    std::vector<std::vector<MemoryOperation>>
        coreOperations(coreCount);
    std::set<int> addresses{0};

    for (const auto& operation : workload) {
        if (operation.coreId >= coreCount) {
            throw std::out_of_range(
                "Invalid core ID in workload"
            );
        }
        coreOperations[operation.coreId]
            .push_back(operation);

        addresses.insert(operation.address);
    }

    std::vector<std::size_t> positions(
        coreCount, 0
    );

    std::vector<MemoryOperation> prefix;

    prefix.reserve(workload.size());

    std::unordered_set<std::string> visitedStates;

    dfs(
        coreOperations,
        positions,
        prefix,
        addresses,
        visitedStates,
        result,
        initialMemoryValue,
        maxStates
    );

    return result;
}
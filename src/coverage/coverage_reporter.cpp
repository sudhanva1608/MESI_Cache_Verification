#include "coverage_reporter.h"

#include "coverage_collector.h"

#include <iomanip>
#include <ostream>
#include <set>

namespace {

const char* toString(Operation operation) {
    switch (operation) {
        case Operation::Read:  return "Read";
        case Operation::Write: return "Write";
    }
    return "UnknownOperation";
}

const char* toString(MESIState state) {
    switch (state) {
        case MESIState::Modified:  return "M";
        case MESIState::Exclusive: return "E";
        case MESIState::Shared:    return "S";
        case MESIState::Invalid:   return "I";
    }
    return "UnknownState";
}

const char* toString(CoherenceAction action) {
    switch (action) {
        case CoherenceAction::None:     return "None";
        case CoherenceAction::BusRd:    return "BusRd";
        case CoherenceAction::BusRdX:   return "BusRdX";
        case CoherenceAction::BusUpgr:  return "BusUpgr";
    }
    return "UnknownAction";
}

std::string describe(const Operation& operation) {
    return toString(operation);
}

std::string describe(const MESIState& state) {
    return toString(state);
}

std::string describe(const CoherenceAction& action) {
    return toString(action);
}

std::string describe(const RequesterTransitionBin& bin) {
    return describe(bin.stateBefore) + " -> " +
           describe(bin.operation) + " -> " +
           describe(bin.stateAfter);
}

std::string describe(const RemoteTransitionBin& bin) {
    return describe(bin.stateBefore) + " -> " +
           describe(bin.stateAfter);
}

std::string describe(const CrossCoverageBin& bin) {
    return describe(bin.stateBefore) + " -> " +
           describe(bin.operation) + " -> " +
           describe(bin.action) + " -> " +
           describe(bin.stateAfter);
}

template <typename Bin>
void printCategory(
    const char* name,
    const std::set<Bin>& expected,
    const std::map<Bin, std::size_t>& hits,
    std::ostream& output
) {
    std::size_t covered = 0;

    for (const auto& bin : expected) {
        auto it = hits.find(bin);

        if (it != hits.end() && it->second > 0) {
            ++covered;
        }
    }

    const double percentage =
        CoverageMetrics::coveragePercent(
            covered,
            expected.size()
        );

    output << "\n" << name << "\n";
    output << "Covered: " << covered
           << "/" << expected.size()
           << " (" << std::fixed << std::setprecision(2)
           << percentage << "%)\n";

    output << "Expected bins:\n";

    for (const auto& bin : expected) {
        auto it = hits.find(bin);

        output << "  " << describe(bin);

        if (it != hits.end() && it->second > 0) {
            output << " [HIT: " << it->second << "]";
        } else {
            output << " [MISSING]";
        }

        output << '\n';
    }

    output << "Unexpected bins:\n";

    bool foundUnexpected = false;

    for (const auto& entry : hits) {
        if (expected.find(entry.first) == expected.end()) {
            foundUnexpected = true;

            output << "  " << describe(entry.first)
                   << " [UNEXPECTED: " << entry.second << "]\n";
        }
    }

    if (!foundUnexpected) {
        output << "  None\n";
    }
}

} // namespace

void printCoverageReport(
    const CoverageMetrics& metrics,
    std::ostream& output
) {
    output << "========================================\n";
    output << "       MESI FUNCTIONAL COVERAGE\n";
    output << "========================================\n";

    output << "Total completed operations: "
           << metrics.totalOperations << "\n";

    // C01: Operation coverage.
    const std::set<Operation> operations = {
        Operation::Read,
        Operation::Write
    };

    printCategory(
        "C01 - Operation Coverage",
        operations,
        metrics.operationHits,
        output
    );

    // C02: Requester state coverage.
    const std::set<MESIState> states = {
        MESIState::Modified,
        MESIState::Exclusive,
        MESIState::Shared,
        MESIState::Invalid
    };

    printCategory(
        "C02 - Requester State Coverage",
        states,
        metrics.stateHits,
        output
    );

    // C03: Requester transition coverage.
    printCategory(
        "C03 - Requester Transition Coverage",
        CoverageCollector::getExpectedRequesterTransitions(),
        metrics.requesterTransitionHits,
        output
    );

    output << "Unexpected requester transitions: "
           << metrics.unexpectedRequesterTransitions << "\n";

    // C04: Coherence action coverage.
    const std::set<CoherenceAction> actions = {
        CoherenceAction::None,
        CoherenceAction::BusRd,
        CoherenceAction::BusRdX,
        CoherenceAction::BusUpgr
    };

    printCategory(
        "C04 - Coherence Action Coverage",
        actions,
        metrics.actionHits,
        output
    );

    output << "Invalid action observations: "
           << metrics.invalidActionObservations << "\n";

    // C05: Remote state transitions.
    printCategory(
        "C05 - Remote Transition Coverage",
        CoverageCollector::getExpectedRemoteTransitions(),
        metrics.remoteTransitionHits,
        output
    );

    output << "Total remote transitions: "
           << metrics.totalRemoteTransitions << "\n";

    output << "Unexpected remote transitions: "
           << metrics.unexpectedRemoteTransitions << "\n";

    // C06: Cross coverage.
    printCategory(
        "C06 - Requester Cross Coverage",
        CoverageCollector::getExpectedCrossTransitions(),
        metrics.crossCoverageHits,
        output
    );

    output << "Unexpected cross transitions: "
           << metrics.unexpectedCrossTransitions << "\n";

    output << "\n========================================\n";
}
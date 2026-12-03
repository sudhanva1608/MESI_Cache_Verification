
#include "csv_exporter.h"
#include <string>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <limits>
#include <locale>
namespace {

std::string escapeCSV(const std::string& value) {

    std::string escaped = "\"";

    for (char ch : value) {

        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }

    escaped += "\"";

    return escaped;
}
std::string workloadToString(WorkloadPattern workload) {

    switch (workload) {

        case WorkloadPattern::Random:
            return "Random";

        case WorkloadPattern::ReadIntensive:
            return "ReadIntensive";

        case WorkloadPattern::WriteIntensive:
            return "WriteIntensive";

        case WorkloadPattern::Hotspot:
            return "Hotspot";

        case WorkloadPattern::PrivateAddress:
            return "PrivateAddress";

        case WorkloadPattern::PingPong:
            return "PingPong";
    }

    throw std::invalid_argument("Invalid workload pattern");
}

std::string schedulingToString(SchedulingPolicy policy) {

    switch (policy) {

        case SchedulingPolicy::Sequential:
            return "Sequential";

        case SchedulingPolicy::RoundRobin:
            return "RoundRobin";

        case SchedulingPolicy::Random:
            return "Random";
    }

    throw std::invalid_argument("Invalid scheduling policy");
}

std::string addressesToString(
    const std::vector<int>& addresses
) {

    std::ostringstream result;

    result.imbue(std::locale::classic());

    for (std::size_t i = 0; i < addresses.size(); i++) {

        if (i > 0) {
            result << ";";
        }

        result << addresses[i];
    }

    return result.str();
}

}



void CSVExporter::writeHeader(
    std::ostream& output
) {
    output
        << "experiment_id,"
        << "workload,"
        << "scheduling_policy,"
        << "workload_seed,"
        << "scheduling_seed,"
        << "core_count,"
        << "operation_count,"
        << "addresses,"
        << "total_accesses,"
        << "read_hits,"
        << "read_misses,"
        << "write_hits,"
        << "write_misses,"
        << "total_hits,"
        << "total_misses,"
        << "hit_rate,"
        << "miss_rate,"
        << "bus_rd,"
        << "bus_rdx,"
        << "bus_upgr,"
        << "total_bus_transactions,"
        << "invalidations,"
        << "writebacks,"
        << "transactions_per_access,"
        << "invalidations_per_transaction,"
        << "writebacks_per_transaction\n";
}
void CSVExporter::writeRow(
    std::ostream& output,
    const ExperimentConfiguration& config,
    const ExperimentMetrics& metrics
) {
const auto& cache = metrics.cacheStatistics;
const auto& coherence = metrics.coherenceStatistics;

std::ostringstream row;

row.imbue(std::locale::classic());

row << std::setprecision(
    std::numeric_limits<double>::max_digits10
);

row
    << escapeCSV(config.experimentId) << ","
    << escapeCSV(workloadToString(config.workload)) << ","
    << escapeCSV(schedulingToString(config.schedulingPolicy)) << ","
    << config.workloadSeed << ","
    << config.schedulingSeed << ","
    << config.coreCount << ","
    << config.operationCount << ","
    << escapeCSV(addressesToString(config.addresses)) << ","        << cache.totalAccesses() << ","
        << cache.readHits << ","
        << cache.readMisses << ","
        << cache.writeHits << ","
        << cache.writeMisses << ","
        << cache.totalHits() << ","
        << cache.totalMisses() << ","
        << cache.hitRate() << ","
        << cache.missRate() << ","
        << coherence.busRdCount << ","
        << coherence.busRdXCount << ","
        << coherence.busUpgrCount << ","
        << coherence.totalBusTransactions() << ","
        << coherence.invalidationCount << ","
        << coherence.writebackCount << ","
        << metrics.busTransactionsPerAccess() << ","
        << metrics.invalidationsPerTransaction() << ","
<< metrics.writebacksPerTransaction() << "\n";

    output << row.str();
}

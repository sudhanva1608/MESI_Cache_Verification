#include "../src/experiments/verification_experiment_runner.h"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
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

  throw std::invalid_argument("Invalid workload");
}

std::string policyToString(SchedulingPolicy policy) {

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
int main() {

  const std::vector<std::size_t> coreCounts = {2, 4, 8};

  const std::vector<int> addresses = {100, 200, 300, 400, 500, 600, 700, 800};

  const std::vector<WorkloadPattern> workloads = {
      WorkloadPattern::Random,         WorkloadPattern::ReadIntensive,
      WorkloadPattern::WriteIntensive, WorkloadPattern::Hotspot,
      WorkloadPattern::PrivateAddress, WorkloadPattern::PingPong};

  const std::vector<SchedulingPolicy> policies = {SchedulingPolicy::Sequential,
                                                  SchedulingPolicy::RoundRobin,
                                                  SchedulingPolicy::Random};

  const std::uint32_t seed = 42;

  const std::size_t operationCount = 10000;
  const std::filesystem::path outputPath =
      "results/metrics/verification_results.csv";

  std::filesystem::create_directories(outputPath.parent_path());

  std::ofstream output(outputPath);

  if (!output.is_open()) {

    std::cerr << "Failed to open output file\n";

    return 1;
  }

  output << std::setprecision(17);

  output << "experiment_id," << "core_count," << "address_count," << "workload,"
         << "scheduling_policy," << "workload_seed," << "scheduling_seed,"
         << "verification_scope," << "total_operations,"
         << "verified_operations," << "passed_operations,"
         << "failed_operations," << "invariant_violations,"
         << "data_violations," << "transition_violations,"
         << "total_violations," << "pass_rate\n";

  std::size_t experimentCounter = 1;
  for (auto coreCount : coreCounts) {

    for (auto workload : workloads) {

      for (auto policy : policies) {

        ExperimentConfiguration config;

        config.experimentId = "VEXP" + std::to_string(experimentCounter);

        config.coreCount = coreCount;

        config.operationCount = operationCount;

        config.addresses = addresses;

        config.workload = workload;

        config.schedulingPolicy = policy;

        config.workloadSeed = seed;

        config.schedulingSeed = seed + 1;

        auto result = VerificationExperimentRunner::run(
            config, VerificationScope::AllTrackedAddresses);

        const auto &metrics = result.verificationMetrics;
        output << config.experimentId << "," << config.coreCount << ","
               << config.addresses.size() << ","
               << workloadToString(config.workload) << ","
               << policyToString(config.schedulingPolicy) << ","
               << config.workloadSeed << "," << config.schedulingSeed << ","
               << "AllTrackedAddresses," << metrics.totalOperations << ","
               << metrics.verifiedOperations << "," << metrics.passedOperations
               << "," << metrics.failedOperations << ","
               << metrics.invariantViolations << "," << metrics.dataViolations
               << "," << metrics.transitionViolations << ","
               << metrics.totalViolations() << "," << metrics.passRate()
               << "\n";

        std::cout << config.experimentId
                  << " | Verified: " << metrics.verifiedOperations
                  << " | Violations: " << metrics.totalViolations()
                  << " | Pass rate: " << metrics.passRate() * 100 << "%\n";

        ++experimentCounter;
      }
    }
  }
  output.close();

  if (!output) {

    std::cerr << "Failed to write verification results\n";

    return 1;
  }

  std::cout << "\nVerification experiments completed.\n";

  std::cout << "Total experiments: " << experimentCounter - 1 << "\n";

  std::cout << "Results saved to: " << outputPath.string() << "\n";

  return 0;
}

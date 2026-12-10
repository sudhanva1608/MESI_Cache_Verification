cmake_minimum_required(VERSION 3.20)

project(MESI_Cache_Verification)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(GTest REQUIRED)

enable_testing()

# Coherence simulator
add_library(mesi_coherence
    src/coherence/mesi_state.cpp
    src/coherence/coherence_manager.cpp
    src/simulator/workload_executor.cpp
    src/simulator/workload_generator.cpp
    src/simulator/execution_scheduler.cpp
    src/metrics/metrics_collector.cpp
    src/metrics/csv_exporter.cpp
    src/experiments/experiment_runner.cpp
)

target_include_directories(mesi_coherence PUBLIC
    src/coherence
)

# Verification engine
add_library(mesi_verification
    src/verification/invariant_checker.cpp
    src/verification/verified_executor.cpp
    src/verification/reference_model.cpp
    src/verification/cache_snapshot.cpp
    src/verification/data_state_checker.cpp
    src/verification/protocol_transition_checker.cpp
    src/verification/schedule_explorer.cpp
    src/verification/state_space_explorer.cpp
    src/verification/state_signature.cpp
    src/verification/dfs_explorer.cpp
    src/experiments/verification_experiment_runner.cpp
    src/experiments/verification_overhead_runner.cpp
    src/experiments/verification_experiment_runner.cpp
    src/experiments/exploration_experiment_runner.cpp
    src/experiments/fault_campaign_runner.cpp
    src/coverage/coverage_collector.cpp
    src/coverage/coverage_reporter.cpp
)

target_include_directories(mesi_verification PUBLIC
    src/verification
)

target_link_libraries(mesi_verification
    PUBLIC
    mesi_coherence
)

# Unit tests
add_executable(mesi_tests
    tests/unit/mesi_state_test.cpp
    tests/unit/cache_test.cpp
    tests/unit/main_memory_test.cpp
    tests/unit/coherence_manager_test.cpp
    tests/unit/transaction_history_test.cpp
    tests/unit/workload_executor_test.cpp
    tests/unit/workload_generator_test.cpp
    tests/integration/workload_integration_test.cpp
    tests/unit/execution_scheduler_test.cpp
    tests/unit/invariant_checker_test.cpp
    tests/integration/verified_executor_test.cpp
    tests/unit/reference_model_test.cpp
    tests/unit/data_verification_test.cpp
    tests/unit/data_state_checker_test.cpp
    tests/unit/cache_statistics_test.cpp
    tests/unit/global_verification_test.cpp
    tests/unit/schedule_explorer_test.cpp
    tests/unit/protocol_transition_checker_test.cpp
    tests/unit/coherence_statistics_test.cpp
    tests/unit/metrics_collector_test.cpp
    tests/unit/state_space_explorer_test.cpp
    tests/unit/state_signature_test.cpp
    tests/unit/csv_exporter_test.cpp
    tests/unit/experiment_runner_test.cpp
    tests/unit/verification_experiment_runner_test.cpp
    tests/unit/verification_overhead_runner_test.cpp
    tests/unit/dfs_explorer_test.cpp
    tests/unit/exploration_comparison_test.cpp
    tests/unit/exploration_experiment_runner_test.cpp
    tests/unit/fault_injection_test.cpp
    tests/unit/fault_campaign_runner_test.cpp
    tests/unit/checker_ablation_test.cpp
    tests/unit/coverage_collector_test.cpp
)
target_link_libraries(mesi_tests
    PRIVATE
    mesi_verification
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(mesi_tests)
add_executable(mesi_experiments
    apps/run_experiments.cpp
)

target_link_libraries(mesi_experiments
    PRIVATE mesi_coherence
)
add_executable(
    mesi_verification_experiments
    apps/run_verification_experiments.cpp
)

target_link_libraries(
    mesi_verification_experiments
    PRIVATE
    mesi_verification
)
add_executable(
    mesi_expanded_experiments
    apps/run_expanded_experiments.cpp
)

target_link_libraries(
    mesi_expanded_experiments
    PRIVATE
    mesi_coherence
)

add_executable(
    mesi_exploration_experiments
    apps/run_exploration_experiments.cpp
)

target_link_libraries(
    mesi_exploration_experiments
    PRIVATE
    mesi_verification
)

add_executable(
    mesi_fault_campaigns
    apps/run_fault_campaigns.cpp
)

target_link_libraries(
    mesi_fault_campaigns
    PRIVATE mesi_verification
)

add_executable(
    mesi_checker_ablation
    apps/run_checker_ablation.cpp
)

target_link_libraries(
    mesi_checker_ablation
    PRIVATE mesi_verification
)
add_executable(mesi_overhead_experiments
    apps/run_overhead_experiments.cpp
)

target_link_libraries(mesi_overhead_experiments
    PRIVATE mesi_verification
)
add_executable(
    mesi_scope_comparison
    apps/run_scope_comparison.cpp
)

target_link_libraries(
    mesi_scope_comparison
    PRIVATE mesi_verification
)

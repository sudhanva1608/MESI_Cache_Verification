#include <gtest/gtest.h>
#include "../../src/simulator/execution_scheduler.h"
#include "../../src/simulator/workload_generator.h"
#include "../../src/simulator/workload_executor.h"

TEST(WorkloadIntegrationTest, ExecutesLargeRandomWorkload) {

    CoherenceManager manager(8);

    WorkloadGenerator generator(42);

    WorkloadExecutor executor(manager);

    auto workload = generator.generate(
        8,
        10000,
        {100, 200, 300, 400, 500},
        0.3
    );

    ASSERT_EQ(workload.size(), 10000);

    ASSERT_NO_THROW(
        executor.executeWorkload(workload)
    );

    const auto& operationHistory =
        executor.getOperationHistory();

    const auto& busHistory =
        manager.getTransactionHistory();

    ASSERT_EQ(operationHistory.size(), 10000);

    EXPECT_EQ(
        operationHistory.front().sequenceNumber,
        1
    );

    EXPECT_EQ(
        operationHistory.back().sequenceNumber,
        10000
    );

    EXPECT_GT(busHistory.size(), 0);

    EXPECT_LE(busHistory.size(), 10000);

    EXPECT_EQ(
        operationHistory.back().busTransactionsAfter,
        busHistory.size()
    );
}
TEST(WorkloadIntegrationTest, ReproducesExecutionWithSameSeed) {

    CoherenceManager manager1(8);
    CoherenceManager manager2(8);

    WorkloadGenerator generator1(42);
    WorkloadGenerator generator2(42);

    WorkloadExecutor executor1(manager1);
    WorkloadExecutor executor2(manager2);

    auto workload1 = generator1.generate(
        8, 10000,
        {100, 200, 300, 400, 500},
        0.3
    );

    auto workload2 = generator2.generate(
        8, 10000,
        {100, 200, 300, 400, 500},
        0.3
    );

    executor1.executeWorkload(workload1);
    executor2.executeWorkload(workload2);

    const auto& history1 =
        executor1.getOperationHistory();

    const auto& history2 =
        executor2.getOperationHistory();

    ASSERT_EQ(history1.size(), 10000);
    ASSERT_EQ(history1.size(), history2.size());

    for (std::size_t i = 0; i < history1.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(history1[i].sequenceNumber,
                  history2[i].sequenceNumber);

        EXPECT_EQ(history1[i].operation.coreId,
                  history2[i].operation.coreId);

        EXPECT_EQ(history1[i].operation.operation,
                  history2[i].operation.operation);

        EXPECT_EQ(history1[i].operation.address,
                  history2[i].operation.address);

        EXPECT_EQ(history1[i].operation.value,
                  history2[i].operation.value);

        EXPECT_EQ(history1[i].readResult,
                  history2[i].readResult);

        EXPECT_EQ(history1[i].busTransactionsBefore,
                  history2[i].busTransactionsBefore);

        EXPECT_EQ(history1[i].busTransactionsAfter,
                  history2[i].busTransactionsAfter);
    }

    EXPECT_EQ(
        manager1.getTransactionHistory().size(),
        manager2.getTransactionHistory().size()
    );
}
TEST(WorkloadIntegrationTest, PrivateAddressMinimizesBusTraffic) {

    CoherenceManager manager(2);

    WorkloadGenerator generator(42);

    WorkloadExecutor executor(manager);

    auto workload = generator.generate(
        2,
        10000,
        {100, 200},
        WorkloadPattern::PrivateAddress
    );

    ASSERT_EQ(workload.size(), 10000);

    executor.executeWorkload(workload);

    const auto& operationHistory =
        executor.getOperationHistory();

    const auto& busHistory =
        manager.getTransactionHistory();

    EXPECT_EQ(operationHistory.size(), 10000);

    EXPECT_EQ(busHistory.size(), 2);

    for (const auto& transaction : busHistory) {

        EXPECT_TRUE(
            transaction.invalidatedCores.empty()
        );
    }
}
TEST(WorkloadIntegrationTest, PingPongMaximizesBusTraffic) {

    CoherenceManager manager(2);

    WorkloadGenerator generator(42);

    WorkloadExecutor executor(manager);

    auto workload = generator.generate(
        2,
        10000,
        {100, 200},
        WorkloadPattern::PingPong
    );

    ASSERT_EQ(workload.size(), 10000);

    executor.executeWorkload(workload);

    const auto& operationHistory =
        executor.getOperationHistory();

    const auto& busHistory =
        manager.getTransactionHistory();

    EXPECT_EQ(operationHistory.size(), 10000);

    ASSERT_EQ(busHistory.size(), 10000);

    for (std::size_t i = 0; i < busHistory.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(
            busHistory[i].action,
            CoherenceAction::BusRdX
        );

        EXPECT_EQ(busHistory[i].address, 100);

        EXPECT_EQ(busHistory[i].requesterCore, i % 2);

        if (i == 0) {

            EXPECT_TRUE(
                busHistory[i].invalidatedCores.empty()
            );

        } else {

            ASSERT_EQ(
                busHistory[i].invalidatedCores.size(), 1
            );

            EXPECT_EQ(
                busHistory[i].invalidatedCores[0],
                1 - (i % 2)
            );
        }
    }
}
TEST(WorkloadIntegrationTest, ExecutesAllSchedulingPolicies) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        8,
        10000,
        {100, 200, 300, 400, 500},
        WorkloadPattern::Random
    );

    ASSERT_EQ(workload.size(), 10000);

    for (auto policy : {
        SchedulingPolicy::Sequential,
        SchedulingPolicy::RoundRobin,
        SchedulingPolicy::Random
    }) {

        SCOPED_TRACE(static_cast<int>(policy));

        CoherenceManager manager(8);

        ExecutionScheduler scheduler(42);

        WorkloadExecutor executor(manager);

        auto scheduled = scheduler.schedule(
            workload,
            8,
            policy
        );

        ASSERT_EQ(scheduled.size(), workload.size());

        ASSERT_NO_THROW(
            executor.executeWorkload(scheduled)
        );

        const auto& operationHistory =
            executor.getOperationHistory();

        const auto& busHistory =
            manager.getTransactionHistory();

        ASSERT_EQ(operationHistory.size(), 10000);

        EXPECT_EQ(
            operationHistory.front().sequenceNumber,
            1
        );

        EXPECT_EQ(
            operationHistory.back().sequenceNumber,
            10000
        );

        EXPECT_GT(busHistory.size(), 0);

        EXPECT_LE(busHistory.size(), 10000);

        EXPECT_EQ(
            operationHistory.back().busTransactionsAfter,
            busHistory.size()
        );
    }
}
TEST(WorkloadIntegrationTest, ReproducesRandomScheduledExecution) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        8,
        10000,
        {100, 200, 300, 400, 500},
        WorkloadPattern::Random
    );

    ExecutionScheduler scheduler1(99);
    ExecutionScheduler scheduler2(99);

    CoherenceManager manager1(8);
    CoherenceManager manager2(8);

    WorkloadExecutor executor1(manager1);
    WorkloadExecutor executor2(manager2);

    auto scheduled1 = scheduler1.schedule(
        workload,
        8,
        SchedulingPolicy::Random
    );

    auto scheduled2 = scheduler2.schedule(
        workload,
        8,
        SchedulingPolicy::Random
    );

    executor1.executeWorkload(scheduled1);
    executor2.executeWorkload(scheduled2);

    const auto& history1 =
        executor1.getOperationHistory();

    const auto& history2 =
        executor2.getOperationHistory();

    ASSERT_EQ(history1.size(), 10000);
    ASSERT_EQ(history1.size(), history2.size());

    for (std::size_t i = 0; i < history1.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(history1[i].sequenceNumber,
                  history2[i].sequenceNumber);

        EXPECT_EQ(history1[i].operation.coreId,
                  history2[i].operation.coreId);

        EXPECT_EQ(history1[i].operation.operation,
                  history2[i].operation.operation);

        EXPECT_EQ(history1[i].operation.address,
                  history2[i].operation.address);

        EXPECT_EQ(history1[i].operation.value,
                  history2[i].operation.value);

        EXPECT_EQ(history1[i].readResult,
                  history2[i].readResult);

        EXPECT_EQ(history1[i].busTransactionsBefore,
                  history2[i].busTransactionsBefore);

        EXPECT_EQ(history1[i].busTransactionsAfter,
                  history2[i].busTransactionsAfter);
    }

    const auto& bus1 = manager1.getTransactionHistory();
    const auto& bus2 = manager2.getTransactionHistory();

    ASSERT_EQ(bus1.size(), bus2.size());

    for (std::size_t i = 0; i < bus1.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(bus1[i].sequenceNumber,
                  bus2[i].sequenceNumber);

        EXPECT_EQ(bus1[i].requesterCore,
                  bus2[i].requesterCore);

        EXPECT_EQ(bus1[i].address, bus2[i].address);

        EXPECT_EQ(bus1[i].action, bus2[i].action);

        EXPECT_EQ(bus1[i].stateBefore,
                  bus2[i].stateBefore);

        EXPECT_EQ(bus1[i].stateAfter,
                  bus2[i].stateAfter);

        EXPECT_EQ(bus1[i].dataBefore,
                  bus2[i].dataBefore);

        EXPECT_EQ(bus1[i].dataAfter,
                  bus2[i].dataAfter);

        EXPECT_EQ(bus1[i].invalidatedCores,
                  bus2[i].invalidatedCores);

        ASSERT_EQ(bus1[i].affectedCores.size(),
                  bus2[i].affectedCores.size());

        for (std::size_t j = 0;
             j < bus1[i].affectedCores.size(); ++j) {

            EXPECT_EQ(bus1[i].affectedCores[j].coreId,
                      bus2[i].affectedCores[j].coreId);

            EXPECT_EQ(bus1[i].affectedCores[j].stateBefore,
                      bus2[i].affectedCores[j].stateBefore);

            EXPECT_EQ(bus1[i].affectedCores[j].stateAfter,
                      bus2[i].affectedCores[j].stateAfter);
        }
    }
}

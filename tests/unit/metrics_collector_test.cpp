#include <gtest/gtest.h>
#include "../../src/metrics/metrics_collector.h"

TEST(MetricsCollectorTest, CollectsCoreCount) {

    CoherenceManager manager(4);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_EQ(metrics.coreCount, 4);
    EXPECT_EQ(metrics.perCoreStatistics.size(), 4);
}

TEST(MetricsCollectorTest, InitiallyZero) {

    CoherenceManager manager(4);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_EQ(metrics.cacheStatistics.totalAccesses(), 0);

    EXPECT_EQ(
        metrics.coherenceStatistics.totalBusTransactions(),
        0
    );
}
TEST(MetricsCollectorTest, CollectsCacheStatistics) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(0, 100);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_EQ(metrics.cacheStatistics.readHits,1);


    EXPECT_EQ(metrics.cacheStatistics.readMisses,1);

    EXPECT_EQ(metrics.cacheStatistics.totalAccesses(),2);

}
TEST(MetricsCollectorTest, CollectsPerCoreStatistics) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(0, 100);

    manager.write(1, 200, 50);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    ASSERT_EQ(metrics.perCoreStatistics.size(), 2);

    EXPECT_EQ(metrics.perCoreStatistics[0].readHits, 1);
    EXPECT_EQ(metrics.perCoreStatistics[0].readMisses, 1);

    EXPECT_EQ(metrics.perCoreStatistics[1].writeMisses, 1);
    EXPECT_EQ(metrics.perCoreStatistics[1].readHits, 0);
}
TEST(MetricsCollectorTest, PreservesSnapshot) {

    CoherenceManager manager(2);

    manager.read(0, 100);

    ExperimentMetrics first =
        MetricsCollector::collect(manager);

    manager.read(0, 100);

    ExperimentMetrics second =
        MetricsCollector::collect(manager);

    EXPECT_EQ(first.cacheStatistics.totalAccesses(), 1);

    EXPECT_EQ(second.cacheStatistics.totalAccesses(), 2);

    EXPECT_EQ(first.cacheStatistics.readHits, 0);

    EXPECT_EQ(second.cacheStatistics.readHits, 1);
}
TEST(MetricsCollectorTest, CollectsCoherenceStatistics) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 100);
    manager.write(0, 100, 50);
    manager.read(1, 100);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_EQ(metrics.coherenceStatistics.busRdCount, 3);

    EXPECT_EQ(metrics.coherenceStatistics.busRdXCount, 0);

    EXPECT_EQ(metrics.coherenceStatistics.busUpgrCount, 1);

    EXPECT_EQ(metrics.coherenceStatistics.invalidationCount, 1);

    EXPECT_EQ(metrics.coherenceStatistics.writebackCount, 1);

    EXPECT_EQ(
        metrics.coherenceStatistics.totalBusTransactions(),
        4
    );
}
TEST(MetricsCollectorTest, HandlesZeroDenominators) {

    CoherenceManager manager(4);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_DOUBLE_EQ(
        metrics.busTransactionsPerAccess(), 0.0
    );

    EXPECT_DOUBLE_EQ(
        metrics.invalidationsPerTransaction(), 0.0
    );

    EXPECT_DOUBLE_EQ(
        metrics.writebacksPerTransaction(), 0.0
    );
}
TEST(MetricsCollectorTest, CalculatesDerivedMetrics) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 100);
    manager.write(0, 100, 50);
    manager.read(1, 100);
    manager.read(1, 100);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_DOUBLE_EQ(
        metrics.busTransactionsPerAccess(), 0.8
    );

    EXPECT_DOUBLE_EQ(
        metrics.invalidationsPerTransaction(), 0.25
    );

    EXPECT_DOUBLE_EQ(
        metrics.writebacksPerTransaction(), 0.25
    );
}

TEST(MetricsCollectorTest, HandlesPrivateAddressWorkload) {

    CoherenceManager manager(4);

    for (std::size_t i = 0; i < 10000; i++) {

        std::size_t core = i % 4;

        int address = 100 + static_cast<int>(core);

        manager.write(core, address, static_cast<int>(i));
    }

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_EQ(metrics.cacheStatistics.totalAccesses(), 10000);

    EXPECT_EQ(metrics.cacheStatistics.writeMisses, 4);

    EXPECT_EQ(metrics.cacheStatistics.writeHits, 9996);

    EXPECT_EQ(
        metrics.coherenceStatistics.totalBusTransactions(),
        4
    );

    EXPECT_EQ(metrics.coherenceStatistics.invalidationCount, 0);

    EXPECT_DOUBLE_EQ(
        metrics.busTransactionsPerAccess(), 0.0004
    );
}
TEST(MetricsCollectorTest, HandlesPingPongWorkload) {

    CoherenceManager manager(2);

    for (std::size_t i = 0; i < 10000; i++) {

        std::size_t core = i % 2;

        manager.write(core, 100, static_cast<int>(i));
    }

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    EXPECT_EQ(metrics.cacheStatistics.totalAccesses(), 10000);

    EXPECT_EQ(metrics.cacheStatistics.writeMisses, 10000);

    EXPECT_EQ(metrics.cacheStatistics.writeHits, 0);

    EXPECT_EQ(
        metrics.coherenceStatistics.totalBusTransactions(),
        10000
    );

    EXPECT_EQ(
        metrics.coherenceStatistics.invalidationCount,
        9999
    );

    EXPECT_DOUBLE_EQ(
        metrics.busTransactionsPerAccess(), 1.0
    );

    EXPECT_DOUBLE_EQ(
        metrics.invalidationsPerTransaction(), 0.9999
    );
}

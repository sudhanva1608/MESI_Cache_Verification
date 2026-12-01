#include <gtest/gtest.h>
#include "../../src/coherence/coherence_manager.h"

TEST(CoherenceStatisticsTest, InitiallyZero) {
    CoherenceManager manager(4);

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.busRdCount, 0);
    EXPECT_EQ(stats.busRdXCount, 0);
    EXPECT_EQ(stats.busUpgrCount, 0);
    EXPECT_EQ(stats.invalidationCount, 0);
    EXPECT_EQ(stats.writebackCount, 0);
    EXPECT_EQ(stats.totalBusTransactions(), 0);
}

TEST(CoherenceStatisticsTest, CountsBusRd) {
    CoherenceManager manager(2);

    manager.read(0, 100);

    EXPECT_EQ(
        manager.getCoherenceStatistics().busRdCount, 1
    );
}

TEST(CoherenceStatisticsTest, CountsBusRdX) {
    CoherenceManager manager(2);

    manager.write(0, 100, 50);

    EXPECT_EQ(
        manager.getCoherenceStatistics().busRdXCount, 1
    );
}

TEST(CoherenceStatisticsTest, CountsBusUpgr) {
    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 100);
    manager.write(0, 100, 50);

    EXPECT_EQ(
        manager.getCoherenceStatistics().busUpgrCount, 1
    );
}

TEST(CoherenceStatisticsTest, ReadHitGeneratesNoTraffic) {
    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(0, 100);

    EXPECT_EQ(
        manager.getCoherenceStatistics()
            .totalBusTransactions(), 1
    );
}
TEST(CoherenceStatisticsTest, ExclusiveWriteGeneratesNoTraffic) {
    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.write(0, 100, 50);

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.busRdCount, 1);
    EXPECT_EQ(stats.busRdXCount, 0);
    EXPECT_EQ(stats.busUpgrCount, 0);
    EXPECT_EQ(stats.totalBusTransactions(), 1);
}

TEST(CoherenceStatisticsTest, ModifiedWriteGeneratesNoTraffic) {
    CoherenceManager manager(2);

    manager.write(0, 100, 50);
    manager.write(0, 100, 75);

    EXPECT_EQ(
        manager.getCoherenceStatistics()
            .totalBusTransactions(), 1
    );
}

TEST(CoherenceStatisticsTest, CountsSingleInvalidation) {
    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 100);
    manager.write(0, 100, 50);

    EXPECT_EQ(
        manager.getCoherenceStatistics()
            .invalidationCount, 1
    );
}

TEST(CoherenceStatisticsTest, CountsMultipleInvalidations) {
    CoherenceManager manager(4);

    for (std::size_t i = 0; i < 4; i++) {
        manager.read(i, 100);
    }

    manager.write(0, 100, 50);

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.invalidationCount, 3);
    EXPECT_EQ(stats.busUpgrCount, 1);
    EXPECT_EQ(stats.totalBusTransactions(), 5);
}

TEST(CoherenceStatisticsTest, CountsModifiedWriteback) {
    CoherenceManager manager(2);

    manager.write(0, 100, 50);
    manager.read(1, 100);

    EXPECT_EQ(
        manager.getCoherenceStatistics()
            .writebackCount, 1
    );

    EXPECT_EQ(manager.readMemory(100), 50);
}

TEST(CoherenceStatisticsTest, CleanReadCausesNoWriteback) {
    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 100);

    EXPECT_EQ(
        manager.getCoherenceStatistics()
            .writebackCount, 0
    );
}

TEST(CoherenceStatisticsTest, MaintainsAddressIsolation) {
    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 200);
    manager.write(0, 100, 50);

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.invalidationCount, 0);
    EXPECT_EQ(stats.writebackCount, 0);
    EXPECT_EQ(stats.totalBusTransactions(), 2);
}
TEST(CoherenceStatisticsTest, MatchesTransactionHistory) {
    CoherenceManager manager(4);

    for (int i = 0; i < 1000; i++) {
        manager.write(i % 4, 100, i);
        manager.read((i + 1) % 4, 100);
    }

    std::size_t busRd = 0;
    std::size_t busRdX = 0;
    std::size_t busUpgr = 0;
    std::size_t invalidations = 0;

    const auto& history = manager.getTransactionHistory();

    for (const auto& transaction : history) {
        if (transaction.action == CoherenceAction::BusRd) {
            busRd++;
        } else if (transaction.action == CoherenceAction::BusRdX) {
            busRdX++;
        } else if (transaction.action == CoherenceAction::BusUpgr) {
            busUpgr++;
        }

        invalidations += transaction.invalidatedCores.size();
    }

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.busRdCount, busRd);
    EXPECT_EQ(stats.busRdXCount, busRdX);
    EXPECT_EQ(stats.busUpgrCount, busUpgr);
    EXPECT_EQ(stats.invalidationCount, invalidations);
    EXPECT_EQ(stats.totalBusTransactions(), history.size());
}

TEST(CoherenceStatisticsTest, HandlesLargePingPongWorkload) {
    CoherenceManager manager(2);

    for (int i = 0; i < 10000; i++) {
        manager.write(i % 2, 100, i);
    }

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.busRdCount, 0);
    EXPECT_EQ(stats.busRdXCount, 10000);
    EXPECT_EQ(stats.busUpgrCount, 0);
    EXPECT_EQ(stats.invalidationCount, 9999);
    EXPECT_EQ(stats.writebackCount, 0);
    EXPECT_EQ(stats.totalBusTransactions(), 10000);
}

TEST(CoherenceStatisticsTest, HandlesPrivateAddressWorkload) {
    CoherenceManager manager(4);

    for (int i = 0; i < 10000; i++) {
        std::size_t core = i % 4;

        manager.write(core, 100 + core, i);
        manager.read(core, 100 + core);
    }

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.busRdCount, 0);
    EXPECT_EQ(stats.busRdXCount, 4);
    EXPECT_EQ(stats.busUpgrCount, 0);
    EXPECT_EQ(stats.invalidationCount, 0);
    EXPECT_EQ(stats.writebackCount, 0);
    EXPECT_EQ(stats.totalBusTransactions(), 4);
}

TEST(CoherenceStatisticsTest, CountsRepeatedWritebacks) {
    CoherenceManager manager(2);

    for (int i = 0; i < 1000; i++) {
        manager.write(0, 100, i);
        manager.read(1, 100);
    }

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.writebackCount, 1000);
    EXPECT_EQ(stats.busRdCount, 1000);
    EXPECT_EQ(stats.busRdXCount, 1);
    EXPECT_EQ(stats.busUpgrCount, 999);
    EXPECT_EQ(stats.invalidationCount, 999);
    EXPECT_EQ(stats.totalBusTransactions(), 2000);
}

TEST(CoherenceStatisticsTest, LegacyInterfaceCountsOnce) {
    CoherenceManager manager(2);

    manager.write(0, 50);
    manager.read(1);

    const auto& stats = manager.getCoherenceStatistics();

    EXPECT_EQ(stats.busRdXCount, 1);
    EXPECT_EQ(stats.busRdCount, 1);
    EXPECT_EQ(stats.writebackCount, 1);
    EXPECT_EQ(stats.totalBusTransactions(), 2);
}

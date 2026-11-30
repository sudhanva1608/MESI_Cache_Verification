#include <gtest/gtest.h>
#include <stdexcept>

#include "../../src/coherence/coherence_manager.h"

TEST(CacheStatisticsTest, InitiallyZero) {

    CoherenceManager manager(2);

    const auto& stats = manager.getCoreStatistics(0);

    EXPECT_EQ(stats.readHits, 0);
    EXPECT_EQ(stats.readMisses, 0);
    EXPECT_EQ(stats.writeHits, 0);
    EXPECT_EQ(stats.writeMisses, 0);

    EXPECT_EQ(stats.totalAccesses(), 0);
    EXPECT_DOUBLE_EQ(stats.hitRate(), 0.0);
    EXPECT_DOUBLE_EQ(stats.missRate(), 0.0);
}

TEST(CacheStatisticsTest, RecordsReadMiss) {

    CoherenceManager manager(2);

    manager.read(0, 100);

    const auto& stats = manager.getCoreStatistics(0);

    EXPECT_EQ(stats.readMisses, 1);
    EXPECT_EQ(stats.readHits, 0);
}

TEST(CacheStatisticsTest, RecordsReadHit) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(0, 100);

    const auto& stats = manager.getCoreStatistics(0);

    EXPECT_EQ(stats.readMisses, 1);
    EXPECT_EQ(stats.readHits, 1);
}

TEST(CacheStatisticsTest, RecordsWriteMiss) {

    CoherenceManager manager(2);

    manager.write(0, 100, 50);

    const auto& stats = manager.getCoreStatistics(0);

    EXPECT_EQ(stats.writeMisses, 1);
    EXPECT_EQ(stats.writeHits, 0);
}

TEST(CacheStatisticsTest, RecordsWriteHit) {

    CoherenceManager manager(2);

    manager.write(0, 100, 50);
    manager.write(0, 100, 75);

    const auto& stats = manager.getCoreStatistics(0);

    EXPECT_EQ(stats.writeMisses, 1);
    EXPECT_EQ(stats.writeHits, 1);
}
TEST(CacheStatisticsTest, MaintainsIndependentCoreStatistics) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(0, 100);

    manager.write(1, 200, 50);

    const auto& core0 = manager.getCoreStatistics(0);
    const auto& core1 = manager.getCoreStatistics(1);

    EXPECT_EQ(core0.readHits, 1);
    EXPECT_EQ(core0.readMisses, 1);
    EXPECT_EQ(core0.totalWrites(), 0);

    EXPECT_EQ(core1.totalReads(), 0);
    EXPECT_EQ(core1.writeMisses, 1);
    EXPECT_EQ(core1.writeHits, 0);
}

TEST(CacheStatisticsTest, AggregatesCoreStatistics) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(0, 100);

    manager.write(1, 200, 50);
    manager.write(1, 200, 75);

    auto total = manager.getTotalStatistics();

    EXPECT_EQ(total.readHits, 1);
    EXPECT_EQ(total.readMisses, 1);
    EXPECT_EQ(total.writeHits, 1);
    EXPECT_EQ(total.writeMisses, 1);

    EXPECT_EQ(total.totalReads(), 2);
    EXPECT_EQ(total.totalWrites(), 2);
    EXPECT_EQ(total.totalAccesses(), 4);
    EXPECT_EQ(total.totalHits(), 2);
    EXPECT_EQ(total.totalMisses(), 2);
}

TEST(CacheStatisticsTest, RecordsMissAfterInvalidation) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.write(1, 100, 50);

    EXPECT_EQ(manager.read(0, 100), 50);

    const auto& stats = manager.getCoreStatistics(0);

    EXPECT_EQ(stats.readMisses, 2);
    EXPECT_EQ(stats.readHits, 0);
}

TEST(CacheStatisticsTest, SharedWriteCountsAsHit) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 100);

    manager.write(0, 100, 50);

    const auto& stats = manager.getCoreStatistics(0);

    EXPECT_EQ(stats.writeHits, 1);
    EXPECT_EQ(stats.writeMisses, 0);

    EXPECT_EQ(
        manager.getTransactionHistory().back().action,
        CoherenceAction::BusUpgr
    );
}

TEST(CacheStatisticsTest, CalculatesCorrectRates) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(0, 100);
    manager.read(0, 100);
    manager.read(0, 100);

    auto total = manager.getTotalStatistics();

    EXPECT_DOUBLE_EQ(total.hitRate(), 0.75);
    EXPECT_DOUBLE_EQ(total.missRate(), 0.25);
}

TEST(CacheStatisticsTest, RejectsInvalidCoreId) {

    CoherenceManager manager(2);

    EXPECT_THROW(
        manager.getCoreStatistics(2),
        std::out_of_range
    );
}
TEST(CacheStatisticsTest, LegacyInterfaceCountsOnce) {

    CoherenceManager manager(2);

    manager.read(0);
    manager.read(0);
    manager.write(0, 50);

    auto total = manager.getTotalStatistics();

    EXPECT_EQ(total.totalAccesses(), 3);
    EXPECT_EQ(total.readMisses, 1);
    EXPECT_EQ(total.readHits, 1);
    EXPECT_EQ(total.writeHits, 1);
}

TEST(CacheStatisticsTest, InvalidOperationsDoNotChangeCounters) {

    CoherenceManager manager(2);

    EXPECT_THROW(
        manager.read(2, 100),
        std::out_of_range
    );

    EXPECT_THROW(
        manager.write(2, 100, 50),
        std::out_of_range
    );

    EXPECT_EQ(
        manager.getTotalStatistics().totalAccesses(),
        0
    );
}

TEST(CacheStatisticsTest, CalculatesWeightedGlobalHitRate) {

    CoherenceManager manager(2);

    for (int i = 0; i < 9; ++i) {
        manager.read(0, 100);
    }

    manager.read(1, 200);

    auto total = manager.getTotalStatistics();

    EXPECT_EQ(total.totalAccesses(), 10);
    EXPECT_EQ(total.totalHits(), 8);
    EXPECT_EQ(total.totalMisses(), 2);

    EXPECT_DOUBLE_EQ(total.hitRate(), 0.8);
    EXPECT_DOUBLE_EQ(total.missRate(), 0.2);
}

TEST(CacheStatisticsTest, HandlesLargeWorkload) {

    CoherenceManager manager(4);

    for (int i = 0; i < 5000; ++i) {

        std::size_t coreId = i % 4;

        manager.write(coreId, 100, i);
        manager.read(coreId, 100);
    }

    auto total = manager.getTotalStatistics();

    EXPECT_EQ(total.totalAccesses(), 10000);

    EXPECT_EQ(total.totalReads(), 5000);
    EXPECT_EQ(total.totalWrites(), 5000);

    EXPECT_EQ(total.readHits, 5000);
    EXPECT_EQ(total.readMisses, 0);

    EXPECT_EQ(total.writeHits, 0);
    EXPECT_EQ(total.writeMisses, 5000);

    EXPECT_DOUBLE_EQ(total.hitRate(), 0.5);
    EXPECT_DOUBLE_EQ(total.missRate(), 0.5);
}

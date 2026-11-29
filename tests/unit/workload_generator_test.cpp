#include <gtest/gtest.h>
#include <algorithm>
#include <stdexcept>

#include "../../src/simulator/workload_generator.h"

TEST(WorkloadGeneratorTest, GeneratesCorrectOperationCount) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 1000, {100, 200, 300}
    );

    EXPECT_EQ(workload.size(), 1000);
}TEST(WorkloadGeneratorTest, GeneratesValidCoreIds) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 1000, {100, 200, 300}
    );

    for (const auto& operation : workload) {
        EXPECT_LT(operation.coreId, 4);
    }
}
TEST(WorkloadGeneratorTest, GeneratesValidAddresses) {

    WorkloadGenerator generator(42);

    std::vector<int> addresses = {
        100, 200, 300
    };

    auto workload = generator.generate(
        4, 1000, addresses
    );

    for (const auto& operation : workload) {

        EXPECT_NE(
            std::find(
                addresses.begin(),
                addresses.end(),
                operation.address
            ),
            addresses.end()
        );
    }
}
TEST(WorkloadGeneratorTest, SameSeedProducesSameWorkload) {

    WorkloadGenerator generator1(42);
    WorkloadGenerator generator2(42);

    auto workload1 = generator1.generate(
        4, 1000, {100, 200, 300}
    );

    auto workload2 = generator2.generate(
        4, 1000, {100, 200, 300}
    );

    ASSERT_EQ(workload1.size(), workload2.size());

    for (std::size_t i = 0; i < workload1.size(); ++i) {

        EXPECT_EQ(workload1[i].coreId,
                  workload2[i].coreId);

        EXPECT_EQ(workload1[i].operation,
                  workload2[i].operation);

        EXPECT_EQ(workload1[i].address,
                  workload2[i].address);

        EXPECT_EQ(workload1[i].value,
                  workload2[i].value);
    }
}
TEST(WorkloadGeneratorTest, GeneratesReadOnlyWorkload) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 1000, {100, 200}, 0.0
    );

    for (const auto& operation : workload) {

        EXPECT_EQ(operation.operation,
                  Operation::Read);

        EXPECT_EQ(operation.value, 0);
    }
}
TEST(WorkloadGeneratorTest, GeneratesWriteOnlyWorkload) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 1000, {100, 200}, 1.0
    );

    for (const auto& operation : workload) {

        EXPECT_EQ(operation.operation,
                  Operation::Write);

        EXPECT_GE(operation.value, 1);
        EXPECT_LE(operation.value, 10000);
    }
}
TEST(WorkloadGeneratorTest, RejectsZeroCores) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(0, 100, {100, 200}),
        std::invalid_argument
    );
}
TEST(WorkloadGeneratorTest, RejectsEmptyAddresses) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(4, 100, {}),
        std::invalid_argument
    );
}
TEST(WorkloadGeneratorTest, RejectsInvalidWriteProbability) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(4, 100, {100}, -0.1),
        std::invalid_argument
    );

    EXPECT_THROW(
        generator.generate(4, 100, {100}, 1.1),
        std::invalid_argument
    );
}
TEST(WorkloadGeneratorTest, HandlesZeroOperations) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 0, {100, 200}
    );

    EXPECT_TRUE(workload.empty());
}
TEST(WorkloadGeneratorTest, GeneratesMixedWorkload) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 10000, {100, 200, 300}, 0.3
    );

    std::size_t writeCount = 0;

    for (const auto& operation : workload) {

        if (operation.operation == Operation::Write) {
            ++writeCount;
        }
    }

    double actualWriteRatio =
        static_cast<double>(writeCount) /
        workload.size();

    EXPECT_NEAR(actualWriteRatio, 0.3, 0.03);
}
TEST(WorkloadGeneratorTest, DifferentSeedsProduceDifferentWorkloads) {

    WorkloadGenerator generator1(42);
    WorkloadGenerator generator2(99);

    auto workload1 = generator1.generate(
        4, 100, {100, 200, 300}
    );

    auto workload2 = generator2.generate(
        4, 100, {100, 200, 300}
    );

    ASSERT_EQ(workload1.size(), workload2.size());

    bool different = false;

    for (std::size_t i = 0; i < workload1.size(); ++i) {

        if (workload1[i].coreId != workload2[i].coreId ||
            workload1[i].operation != workload2[i].operation ||
            workload1[i].address != workload2[i].address ||
            workload1[i].value != workload2[i].value) {

            different = true;
            break;
        }
    }

    EXPECT_TRUE(different);
}
TEST(WorkloadGeneratorTest, GeneratesRandomPattern) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 10000, {100, 200, 300, 400},
        WorkloadPattern::Random
    );

    ASSERT_EQ(workload.size(), 10000);

    std::size_t writeCount = 0;

    for (const auto& operation : workload) {
        if (operation.operation == Operation::Write) {
            ++writeCount;
        }
    }

    double writeRatio =
        static_cast<double>(writeCount) / workload.size();

    EXPECT_NEAR(writeRatio, 0.5, 0.03);
}

TEST(WorkloadGeneratorTest, GeneratesReadIntensivePattern) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 10000, {100, 200, 300, 400},
        WorkloadPattern::ReadIntensive
    );

    ASSERT_EQ(workload.size(), 10000);

    std::size_t readCount = 0;

    for (const auto& operation : workload) {
        if (operation.operation == Operation::Read) {
            ++readCount;
        }
    }

    double readRatio =
        static_cast<double>(readCount) / workload.size();

    EXPECT_NEAR(readRatio, 0.9, 0.03);
}

TEST(WorkloadGeneratorTest, GeneratesWriteIntensivePattern) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 10000, {100, 200, 300, 400},
        WorkloadPattern::WriteIntensive
    );

    ASSERT_EQ(workload.size(), 10000);

    std::size_t writeCount = 0;

    for (const auto& operation : workload) {
        if (operation.operation == Operation::Write) {
            ++writeCount;
        }
    }

    double writeRatio =
        static_cast<double>(writeCount) / workload.size();

    EXPECT_NEAR(writeRatio, 0.9, 0.03);
}	
TEST(WorkloadGeneratorTest, GeneratesHotspotPattern) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 10000, {100, 200, 300, 400},
        WorkloadPattern::Hotspot
    );

    ASSERT_EQ(workload.size(), 10000);

    std::size_t hotspotCount = 0;

    for (const auto& operation : workload) {
        if (operation.address == 100) {
            ++hotspotCount;
        }
    }

    double hotspotRatio =
        static_cast<double>(hotspotCount) / workload.size();

    EXPECT_NEAR(hotspotRatio, 0.8, 0.03);
}

TEST(WorkloadGeneratorTest, GeneratesPrivateAddressPattern) {

    WorkloadGenerator generator(42);

    std::vector<int> addresses = {
        100, 200, 300, 400
    };

    auto workload = generator.generate(
        4, 10000, addresses,
        WorkloadPattern::PrivateAddress
    );

    ASSERT_EQ(workload.size(), 10000);

    for (const auto& operation : workload) {

        ASSERT_LT(operation.coreId, addresses.size());

        EXPECT_EQ(
            operation.address,
            addresses[operation.coreId]
        );
    }
}

TEST(WorkloadGeneratorTest, GeneratesPingPongPattern) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 10000, {100, 200, 300, 400},
        WorkloadPattern::PingPong
    );

    ASSERT_EQ(workload.size(), 10000);

    for (std::size_t i = 0; i < workload.size(); ++i) {

        SCOPED_TRACE(i);

        EXPECT_EQ(workload[i].coreId, i % 2);

        EXPECT_EQ(workload[i].address, 100);

        EXPECT_EQ(
            workload[i].operation,
            Operation::Write
        );

        EXPECT_GE(workload[i].value, 1);
        EXPECT_LE(workload[i].value, 10000);
    }
}
TEST(WorkloadGeneratorTest, PrivateAddressRejectsInsufficientAddresses) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(
            4, 100, {100, 200},
            WorkloadPattern::PrivateAddress
        ),
        std::invalid_argument
    );
}

TEST(WorkloadGeneratorTest, PrivateAddressRejectsDuplicateAddresses) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(
            4, 100, {100, 200, 100, 400},
            WorkloadPattern::PrivateAddress
        ),
        std::invalid_argument
    );
}

TEST(WorkloadGeneratorTest, HotspotRejectsDuplicateAddresses) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(
            4, 100, {100, 200, 100},
            WorkloadPattern::Hotspot
        ),
        std::invalid_argument
    );
}

TEST(WorkloadGeneratorTest, HotspotHandlesSingleAddress) {

    WorkloadGenerator generator(42);

    auto workload = generator.generate(
        4, 1000, {100},
        WorkloadPattern::Hotspot
    );

    ASSERT_EQ(workload.size(), 1000);

    for (const auto& operation : workload) {
        EXPECT_EQ(operation.address, 100);
    }
}

TEST(WorkloadGeneratorTest, PingPongRejectsSingleCore) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(
            1, 100, {100},
            WorkloadPattern::PingPong
        ),
        std::invalid_argument
    );
}

TEST(WorkloadGeneratorTest, PingPongRejectsEmptyAddresses) {

    WorkloadGenerator generator(42);

    EXPECT_THROW(
        generator.generate(
            4, 100, {},
            WorkloadPattern::PingPong
        ),
        std::invalid_argument
    );
}

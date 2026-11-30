#include <gtest/gtest.h>

#include "../../src/verification/verified_executor.h"


// Test 1: Global verification accepts valid workloads

TEST(GlobalVerificationTest, AcceptsValidMultipleAddresses) {

    CoherenceManager manager(2);

    VerifiedExecutor executor(
        manager,
        2,
        0,
        VerificationScope::AllTrackedAddresses
    );

    executor.execute({0, Operation::Write, 100, 500});
    executor.execute({1, Operation::Write, 200, 800});
    executor.execute({1, Operation::Read, 100, 0});
    executor.execute({0, Operation::Read, 200, 0});

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_EQ(executor.getViolationCount(), 0u);
}


// Test 2: Local verification misses unrelated corruption

TEST(GlobalVerificationTest, LocalCheckMissesOtherAddress) {

    CoherenceManager manager(2);

    VerifiedExecutor executor(
        manager,
        2,
        0,
        VerificationScope::AccessedAddress
    );

    executor.execute({0, Operation::Write, 100, 500});

    // Introduce a synthetic data mismatch at address 100.
    manager.write(0, 100, 900);

    // Perform an operation on a different address.
    executor.execute({1, Operation::Write, 200, 800});

    EXPECT_FALSE(executor.hasViolations());
}


// Test 3: Global verification detects unrelated corruption

TEST(GlobalVerificationTest, DetectsOtherAddressMismatch) {
    CoherenceManager manager(2);
    VerifiedExecutor executor(
        manager,
        2,
        0,
        VerificationScope::AllTrackedAddresses
    );
    executor.execute({0, Operation::Write, 100, 500});
    // Introduce the same synthetic mismatch.
    manager.write(0, 100, 900);
    executor.execute({1, Operation::Write, 200, 800});
    EXPECT_TRUE(executor.hasViolations());
    EXPECT_EQ(executor.getViolationCount(), 1u);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_TRUE(record.violations.empty());

    ASSERT_EQ(record.dataViolations.size(), 1u);

    const auto& violation = record.dataViolations[0];

    EXPECT_EQ(violation.address, 100);
    EXPECT_EQ(violation.expectedValue, 500);
    EXPECT_EQ(violation.actualValue, 900);

    EXPECT_EQ(
        violation.type,
        DataViolationType::AuthoritativeValueMismatch
    );

    ASSERT_TRUE(violation.coreId.has_value());
    EXPECT_EQ(violation.coreId.value(), 0u);
}
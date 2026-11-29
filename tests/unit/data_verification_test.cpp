#include <gtest/gtest.h>

#include "../../src/verification/verified_executor.h"


// Test 1: Correct initial memory value

TEST(DataVerificationTest, AcceptsCorrectInitialRead) {

    CoherenceManager manager(2, 100);
    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({
        0, Operation::Read, 0, 0
    });

    const auto& history =
        executor.getVerificationHistory();

    ASSERT_EQ(history.size(), 1u);

    EXPECT_TRUE(history[0].passed());
    EXPECT_TRUE(history[0].dataViolations.empty());
    EXPECT_FALSE(executor.hasViolations());
}


// Test 2: Latest write visible across cores

TEST(DataVerificationTest, AcceptsLatestWrittenValue) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.execute({
        0, Operation::Write, 100, 500
    });

    executor.execute({
        1, Operation::Read, 100, 0
    });

    executor.execute({
        0, Operation::Write, 100, 800
    });

    executor.execute({
        1, Operation::Read, 100, 0
    });

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_EQ(executor.getViolationCount(), 0u);

    ASSERT_EQ(
        executor.getVerificationHistory().size(),
        4u
    );
}


// Test 3: Detect synthetic data mismatch

TEST(DataVerificationTest, DetectsIncorrectReadValue) {

    CoherenceManager manager(2);
    VerifiedExecutor executor(manager, 2);

    executor.execute({
        0, Operation::Write, 100, 500
    });

    // Deliberately introduce a synthetic mismatch.
    manager.write(0, 100, 800);

    executor.execute({
        1, Operation::Read, 100, 0
    });

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_TRUE(record.violations.empty());

    ASSERT_EQ(record.dataViolations.size(), 2u);

    // Read-result violation
    const auto& readViolation =
        record.dataViolations[0];

    EXPECT_EQ(
        readViolation.type,
        DataViolationType::ReadMismatch
    );

    ASSERT_TRUE(readViolation.coreId.has_value());

    EXPECT_EQ(readViolation.coreId.value(), 1u);
    EXPECT_EQ(readViolation.address, 100);
    EXPECT_EQ(readViolation.expectedValue, 500);
    EXPECT_EQ(readViolation.actualValue, 800);

    // Authoritative stored-data violation
    const auto& stateViolation =
        record.dataViolations[1];

    EXPECT_EQ(
        stateViolation.type,
        DataViolationType::AuthoritativeValueMismatch
    );

    EXPECT_FALSE(stateViolation.coreId.has_value());
    EXPECT_EQ(stateViolation.address, 100);
    EXPECT_EQ(stateViolation.expectedValue, 500);
    EXPECT_EQ(stateViolation.actualValue, 800);

    EXPECT_FALSE(record.passed());
    EXPECT_TRUE(executor.hasViolations());
    EXPECT_EQ(executor.getViolationCount(), 2u);
}

// Test 4: Verify combined pass/fail logic

TEST(DataVerificationTest, EvaluatesBothViolationTypes) {

    VerificationRecord record{};

    // Neither violation exists.
    EXPECT_TRUE(record.passed());

    // Only invariant violation exists.
    record.violations.push_back({
        InvariantType::ModifiedExclusivity,
        100,
        {0, 1},
        "Multiple valid owners"
    });

    EXPECT_FALSE(record.passed());

    // Both violation types exist.
    record.dataViolations.push_back({
        1,
        100,
        500,
        800
    });

    EXPECT_FALSE(record.passed());

    // Only data violation exists.
    record.violations.clear();

    EXPECT_FALSE(record.passed());

    // Neither violation exists.
    record.dataViolations.clear();

    EXPECT_TRUE(record.passed());
}
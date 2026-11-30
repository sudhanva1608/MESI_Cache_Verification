#include <gtest/gtest.h>

#include "../../src/verification/data_state_checker.h"


// Test 1: Correct Modified data despite stale memory

TEST(DataStateCheckerTest, AcceptsCorrectModifiedData) {

    ReferenceModel reference;
    reference.write(100, 800);

    AddressSnapshot snapshot = {
        100,
        500,
        {
            {0, MESIState::Modified, 800},
            {1, MESIState::Invalid, 0}
        }
    };

    DataStateChecker checker;

    EXPECT_TRUE(
        checker.checkSnapshot(snapshot, reference).empty()
    );
}


// Test 2: Incorrect Modified data

TEST(DataStateCheckerTest, DetectsIncorrectModifiedData) {

    ReferenceModel reference;
    reference.write(100, 800);

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Modified, 500},
            {1, MESIState::Invalid, 0}
        }
    };

    DataStateChecker checker;

    auto violations =
        checker.checkSnapshot(snapshot, reference);

    ASSERT_EQ(violations.size(), 1u);

    const auto& violation = violations[0];

    ASSERT_TRUE(violation.coreId.has_value());

    EXPECT_EQ(violation.coreId.value(), 0u);
    EXPECT_EQ(violation.address, 100);
    EXPECT_EQ(violation.expectedValue, 800);
    EXPECT_EQ(violation.actualValue, 500);

    EXPECT_EQ(
        violation.type,
        DataViolationType::AuthoritativeValueMismatch
    );
}


// Test 3: Incorrect main memory data

TEST(DataStateCheckerTest, DetectsIncorrectMainMemory) {

    ReferenceModel reference;
    reference.write(100, 800);

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Invalid, 800},
            {1, MESIState::Invalid, 500}
        }
    };

    DataStateChecker checker;

    auto violations =
        checker.checkSnapshot(snapshot, reference);

    ASSERT_EQ(violations.size(), 1u);

    const auto& violation = violations[0];

    EXPECT_FALSE(violation.coreId.has_value());
    EXPECT_EQ(violation.address, 100);
    EXPECT_EQ(violation.expectedValue, 800);
    EXPECT_EQ(violation.actualValue, 100);

    EXPECT_EQ(
        violation.type,
        DataViolationType::AuthoritativeValueMismatch
    );
}


// Test 4: Correct clean Shared copies

TEST(DataStateCheckerTest, AcceptsCorrectSharedData) {

    ReferenceModel reference;
    reference.write(100, 800);

    AddressSnapshot snapshot = {
        100,
        800,
        {
            {0, MESIState::Shared, 800},
            {1, MESIState::Shared, 800}
        }
    };

    DataStateChecker checker;

    EXPECT_TRUE(
        checker.checkSnapshot(snapshot, reference).empty()
    );
}


// Test 5: No cached copies exist

TEST(DataStateCheckerTest, AcceptsUncachedAddress) {

    ReferenceModel reference;

    AddressSnapshot snapshot = {
        100,
        0,
        {}
    };

    DataStateChecker checker;

    EXPECT_TRUE(
        checker.checkSnapshot(snapshot, reference).empty()
    );
}


// Test 6: Multiple Modified owners

TEST(DataStateCheckerTest, HandlesAmbiguousOwnership) {

    ReferenceModel reference;
    reference.write(100, 800);

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Modified, 500},
            {1, MESIState::Modified, 800}
        }
    };

    DataStateChecker dataChecker;
    InvariantChecker invariantChecker;

    // Authoritative comparison is skipped.
    EXPECT_TRUE(
        dataChecker.checkSnapshot(snapshot, reference).empty()
    );

    // Structural violation must still be detected.
    auto violations =
        invariantChecker.checkSnapshot(snapshot);

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        InvariantType::ModifiedExclusivity
    );
}
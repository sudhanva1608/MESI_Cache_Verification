#include <gtest/gtest.h>

#include "../../src/verification/invariant_checker.h"

TEST(InvariantCheckerTest, AcceptsValidModifiedOwner) {
    InvariantChecker checker;
    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Modified, 500},
            {1, MESIState::Invalid, 900}
        }
    };
    auto violations = checker.checkSnapshot(snapshot);
    EXPECT_TRUE(violations.empty());
}

TEST(InvariantCheckerTest, DetectsMultipleModifiedOwners) {
    InvariantChecker checker;
    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Modified, 500},
            {1, MESIState::Modified, 800}
        }
    };
    auto violations = checker.checkSnapshot(snapshot);
    ASSERT_EQ(violations.size(), 1u);
    EXPECT_EQ(
        violations[0].type,
        InvariantType::ModifiedExclusivity
    );
    EXPECT_EQ(violations[0].address, 100);
    ASSERT_EQ(violations[0].coreIds.size(), 2u);
    EXPECT_EQ(violations[0].coreIds[0], 0u);
    EXPECT_EQ(violations[0].coreIds[1], 1u);
}

// Test 3 — INV-01: Modified with Shared copy

TEST(InvariantCheckerTest, DetectsModifiedWithSharedCopy) {

    InvariantChecker checker;

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Modified, 500},
            {1, MESIState::Shared, 100}
        }
    };

    auto violations = checker.checkSnapshot(snapshot);

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        InvariantType::ModifiedExclusivity
    );
}


// Test 4 — INV-02: Exclusive with Shared copy

TEST(InvariantCheckerTest, DetectsExclusiveWithSharedCopy) {

    InvariantChecker checker;

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Exclusive, 100},
            {1, MESIState::Shared, 100}
        }
    };

    auto violations = checker.checkSnapshot(snapshot);

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        InvariantType::ExclusiveOwnership
    );
}


// Test 5 — Multiple simultaneous violations

TEST(InvariantCheckerTest, DetectsMultipleViolations) {

    InvariantChecker checker;

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Modified, 500},
            {1, MESIState::Exclusive, 100}
        }
    };

    auto violations = checker.checkSnapshot(snapshot);

    ASSERT_EQ(violations.size(), 2u);

    EXPECT_EQ(
        violations[0].type,
        InvariantType::ModifiedExclusivity
    );

    EXPECT_EQ(
        violations[1].type,
        InvariantType::ExclusiveOwnership
    );
}


// Test 6 — INV-03: Inconsistent Shared data

TEST(InvariantCheckerTest, DetectsSharedDataMismatch) {

    InvariantChecker checker;

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Shared, 100},
            {1, MESIState::Shared, 200}
        }
    };

    auto violations = checker.checkSnapshot(snapshot);

    ASSERT_EQ(violations.size(), 2u);

    EXPECT_EQ(
        violations[0].type,
        InvariantType::SharedDataConsistency
    );

    EXPECT_EQ(
        violations[1].type,
        InvariantType::CleanDataConsistency
    );
}


// Test 7 — INV-04: Consistent but stale Shared data

TEST(InvariantCheckerTest, DetectsStaleSharedCopies) {

    InvariantChecker checker;

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Shared, 200},
            {1, MESIState::Shared, 200}
        }
    };

    auto violations = checker.checkSnapshot(snapshot);

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        InvariantType::CleanDataConsistency
    );
}


// Test 8 — Invalid data must be ignored

TEST(InvariantCheckerTest, IgnoresInvalidData) {

    InvariantChecker checker;

    AddressSnapshot snapshot = {
        100,
        100,
        {
            {0, MESIState::Invalid, 500},
            {1, MESIState::Invalid, 900}
        }
    };

    EXPECT_TRUE(
        checker.checkSnapshot(snapshot).empty()
    );
}


// Test 9 — Integration with actual simulator

TEST(InvariantCheckerTest, ChecksActualSimulator) {

    CoherenceManager manager(2, 100);
    InvariantChecker checker;

    manager.read(0);
    manager.read(1);

    EXPECT_TRUE(
        checker.checkAddress(manager, 2, 0).empty()
    );

    manager.write(0, 500);

    EXPECT_TRUE(
        checker.checkAddress(manager, 2, 0).empty()
    );

    manager.read(1);

    EXPECT_TRUE(
        checker.checkAddress(manager, 2, 0).empty()
    );
}
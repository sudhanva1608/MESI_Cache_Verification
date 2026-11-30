#include <gtest/gtest.h>

#include "../../src/verification/protocol_transition_checker.h"
#include "../../src/simulator/workload_executor.h"

namespace {

std::vector<TransitionViolation> checkInvalidationList(
    const std::vector<std::size_t>& invalidatedCores
) {
    CoherenceManager manager(4);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    // Cores 0, 1 and 2 acquire Shared copies.
    manager.read(0, 100);
    manager.read(1, 100);
    manager.read(2, 100);

    // Core 3 has no valid copy.

    auto before = captureSnapshot(manager, 4, 100);

    executor.execute({
        0, Operation::Write, 100, 500
    });

    auto after = captureSnapshot(manager, 4, 100);

    const auto& record =
        executor.getOperationHistory().back();

    auto transactions =
        manager.getTransactionHistory();

    // Replace the recorded invalidation list.
    transactions.at(
        record.busTransactionsBefore
    ).invalidatedCores = invalidatedCores;

    return checker.checkTransition(
        before,
        after,
        record,
        transactions
    );
}

}

// Test #1 - Read miss grants exclusive ownership
TEST(ProtocolTransitionCheckerTest, AcceptsReadMissToExclusive) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    EXPECT_TRUE(violations.empty());
}


// Test #2 - Read miss shares modified cache data
TEST(ProtocolTransitionCheckerTest, AcceptsReadMissToShared) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    manager.write(1, 100, 500);

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    EXPECT_TRUE(violations.empty());
}
// Test #3 - Exclusive owner writes without bus transaction
TEST(ProtocolTransitionCheckerTest, AcceptsSilentExclusiveWrite) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    manager.read(0, 100);

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Write, 100, 500});

    auto after = captureSnapshot(manager, 2, 100);

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    EXPECT_TRUE(violations.empty());
}


// Test #4 - Shared writer upgrades and invalidates peers
TEST(ProtocolTransitionCheckerTest, AcceptsSharedUpgrade) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    manager.read(0, 100);
    manager.read(1, 100);

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Write, 100, 500});

    auto after = captureSnapshot(manager, 2, 100);

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    EXPECT_TRUE(violations.empty());
}
// Test #5 - Detect missing bus transaction after operation
TEST(ProtocolTransitionCheckerTest, DetectsMissingTransaction) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    auto record = executor.getOperationHistory().back();

    // Simulate an operation that generated no bus transaction.
    record.busTransactionsAfter =
        record.busTransactionsBefore;

    auto violations = checker.checkTransition(
        before,
        after,
        record,
        manager.getTransactionHistory()
    );

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectBusTransactionCount
    );
}
// Test #6 - Detect incorrect coherence action in history
TEST(ProtocolTransitionCheckerTest, DetectsIncorrectBusAction) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    const auto& record =
        executor.getOperationHistory().back();

    auto transactions = manager.getTransactionHistory();

    // Corrupt the recorded bus action.
    transactions[record.busTransactionsBefore].action =
        CoherenceAction::BusRdX;

    auto violations = checker.checkTransition(
        before,
        after,
        record,
        transactions
    );

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectBusAction
    );
}
// Test #7 - Detect incorrect requester MESI state after read
TEST(ProtocolTransitionCheckerTest, DetectsIncorrectRequesterState) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    // Corrupt the observed resulting state.
    for (auto& line : after.cacheLines) {

        if (line.coreId == 0) {
            line.state = MESIState::Shared;
        }
    }

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectRequesterState
    );
}
// Test #8 - Reject transaction history range beyond recorded entries
TEST(ProtocolTransitionCheckerTest, RejectsInvalidHistoryRange) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    auto record = executor.getOperationHistory().back();

    record.busTransactionsAfter =
        manager.getTransactionHistory().size() + 10;

    auto violations = checker.checkTransition(
        before,
        after,
        record,
        manager.getTransactionHistory()
    );

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectBusTransactionCount
    );
}
// Test #9 - Remote modified owner downgrades on read
TEST(ProtocolTransitionCheckerTest, AcceptsRemoteDowngrade) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    manager.write(1, 100, 500);

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    EXPECT_TRUE(violations.empty());
}
// Test #10 - Detect incorrect remote downgrade to invalid
TEST(ProtocolTransitionCheckerTest, DetectsIncorrectRemoteDowngrade) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    manager.write(1, 100, 500);

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    // Simulate unnecessary invalidation.
    for (auto& line : after.cacheLines) {

        if (line.coreId == 1) {
            line.state = MESIState::Invalid;
        }
    }

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectRemoteState
    );

    EXPECT_EQ(violations[0].coreId, 1u);
    EXPECT_EQ(violations[0].address, 100);
}
// Test #11 - Detect remote copy left valid after write
TEST(ProtocolTransitionCheckerTest, DetectsMissingInvalidation) {

    CoherenceManager manager(3);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    manager.read(0, 100);
    manager.read(1, 100);
    manager.read(2, 100);

    auto before = captureSnapshot(manager, 3, 100);

    executor.execute({0, Operation::Write, 100, 500});

    auto after = captureSnapshot(manager, 3, 100);

    // Simulate Core 2 failing to invalidate its copy.
    for (auto& line : after.cacheLines) {

        if (line.coreId == 2) {
            line.state = MESIState::Shared;
        }
    }

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectRemoteState
    );

    EXPECT_EQ(violations[0].coreId, 2u);
}
// Test #12 - Detect unexpected allocation on remote cache
TEST(ProtocolTransitionCheckerTest, DetectsUnexpectedRemoteCopy) {

    CoherenceManager manager(2);
    WorkloadExecutor executor(manager);
    ProtocolTransitionChecker checker;

    auto before = captureSnapshot(manager, 2, 100);

    executor.execute({0, Operation::Read, 100, 0});

    auto after = captureSnapshot(manager, 2, 100);

    // Simulate an unexpected remote cache allocation.
    after.cacheLines.push_back({
        1,
        MESIState::Shared,
        0
    });

    auto violations = checker.checkTransition(
        before,
        after,
        executor.getOperationHistory().back(),
        manager.getTransactionHistory()
    );

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectRemoteState
    );

    EXPECT_EQ(violations[0].coreId, 1u);
}

// Test #13 - Accept valid recorded invalidation list
TEST(ProtocolTransitionCheckerTest,
     AcceptsCorrectInvalidationList) {

    auto violations = checkInvalidationList({1, 2});

    EXPECT_TRUE(violations.empty());
}

// Test #14 - Accept reordered invalidation core list
TEST(ProtocolTransitionCheckerTest,
     AcceptsReorderedInvalidationList) {

    auto violations = checkInvalidationList({2, 1});

    EXPECT_TRUE(violations.empty());
}

// Test #15 - Detect missing core from invalidation list
TEST(ProtocolTransitionCheckerTest,
     DetectsMissingInvalidationRecord) {

    auto violations = checkInvalidationList({1});

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectInvalidationList
    );

    EXPECT_EQ(violations[0].address, 100);
    EXPECT_EQ(violations[0].coreId, 0u);
}

// Test #16 - Detect unexpected extra invalidation entries
TEST(ProtocolTransitionCheckerTest,
     DetectsUnexpectedInvalidationRecord) {

    auto violations = checkInvalidationList({1, 2, 3});

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectInvalidationList
    );
}
// Test #17 - Detect duplicate core in invalidation list
TEST(ProtocolTransitionCheckerTest,
     DetectsDuplicateInvalidationRecord) {

    auto violations = checkInvalidationList({1, 2, 2});

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectInvalidationList
    );
}

// Test #18 - Detect requester listed among invalidated cores
TEST(ProtocolTransitionCheckerTest,
     DetectsRequesterInInvalidationList) {

    auto violations = checkInvalidationList({0, 1, 2});

    ASSERT_EQ(violations.size(), 1u);

    EXPECT_EQ(
        violations[0].type,
        TransitionViolationType::IncorrectInvalidationList
    );
}
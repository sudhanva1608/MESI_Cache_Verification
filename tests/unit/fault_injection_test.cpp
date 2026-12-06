#include <gtest/gtest.h>

#include "../../src/coherence/coherence_manager.h"
#include "../../src/verification/verified_executor.h"
#include "../../src/faults/fault_injector.h"

// TEST 1 - Verify faults are disabled by default.
TEST(FaultInjectionTest, DisabledByDefault) {
    CoherenceManager manager(2, 100);

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({1, Operation::Read, 0, 0});
    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_EQ(manager.getFaultType(), FaultType::None);
    EXPECT_EQ(manager.getFaultActivationCount(), 0);
    EXPECT_FALSE(manager.wasFaultActivated());

    EXPECT_FALSE(executor.hasViolations());
}

// TEST 2 - Verify F01 activation and independent detection.
TEST(FaultInjectionTest, SkipInvalidationDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipInvalidation}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_FALSE(manager.wasFaultActivated());

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());
    EXPECT_FALSE(record.violations.empty());
    EXPECT_FALSE(record.transitionViolations.empty());
}

// TEST 3 - Verify F01 produces illegal Modified and Shared copies.
TEST(FaultInjectionTest, SkipInvalidationStateCorruption) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipInvalidation}
    );

    manager.read(0, 0);
    manager.read(1, 0);
    manager.write(0, 0, 500);

    const auto* line0 =
        manager.getCache(0).findLine(0);

    const auto* line1 =
        manager.getCache(1).findLine(0);

    ASSERT_NE(line0, nullptr);
    ASSERT_NE(line1, nullptr);

    EXPECT_EQ(line0->state, MESIState::Modified);
    EXPECT_EQ(line1->state, MESIState::Shared);

    EXPECT_EQ(line0->data, 500);
    EXPECT_EQ(line1->data, 100);
}

// TEST 4 - Verify F01 does not activate on a single-core workload.
TEST(FaultInjectionTest, SkipInvalidationNotActivated) {
    CoherenceManager manager(
        1, 100, {FaultType::SkipInvalidation}
    );

    VerifiedExecutor executor(manager, 1, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({0, Operation::Write, 0, 500});
    executor.execute({0, Operation::Read, 0, 0});

    EXPECT_FALSE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 0);
    EXPECT_FALSE(executor.hasViolations());
}

// TEST 5 - Verify F01 counts each skipped remote invalidation.
TEST(FaultInjectionTest, MultipleSkippedInvalidations) {
    CoherenceManager manager(
        4, 100, {FaultType::SkipInvalidation}
    );

    VerifiedExecutor executor(manager, 4, 100);

    for (std::size_t core = 0; core < 4; ++core) {
        executor.execute({
            core, Operation::Read, 0, 0
        });
    }

    EXPECT_FALSE(executor.hasViolations());

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_EQ(manager.getFaultActivationCount(), 3);
    EXPECT_TRUE(executor.hasViolations());
}

// TEST 6 - Verify F02 activation and independent detection.
TEST(FaultInjectionTest, SkipDowngradeDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipDowngrade}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_FALSE(manager.wasFaultActivated());

    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());
    EXPECT_FALSE(record.violations.empty());
    EXPECT_FALSE(record.transitionViolations.empty());
}

// TEST 7 - Verify F02 corrupts ownership but preserves data.
TEST(FaultInjectionTest, SkipDowngradeStateCorruption) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipDowngrade}
    );

    manager.write(0, 0, 500);

    int value = manager.read(1, 0);

    const auto* line0 =
        manager.getCache(0).findLine(0);

    const auto* line1 =
        manager.getCache(1).findLine(0);

    ASSERT_NE(line0, nullptr);
    ASSERT_NE(line1, nullptr);

    EXPECT_EQ(line0->state, MESIState::Modified);
    EXPECT_EQ(line1->state, MESIState::Shared);

    EXPECT_EQ(value, 500);
    EXPECT_EQ(manager.readMemory(0), 500);
}

// TEST 8 - Verify F02 does not activate on clean shared reads.
TEST(FaultInjectionTest, SkipDowngradeNotActivated) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipDowngrade}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_FALSE(manager.wasFaultActivated());
    EXPECT_FALSE(executor.hasViolations());
}

// TEST 9 - Verify F03 activation and data violation detection.
TEST(FaultInjectionTest, StaleReadDataDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::StaleReadData}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_FALSE(executor.hasViolations());

    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());
    EXPECT_FALSE(record.dataViolations.empty());

    const auto& operationRecord =
        executor.getOperationHistory().back();

    ASSERT_TRUE(operationRecord.readResult.has_value());
    EXPECT_EQ(operationRecord.readResult.value(), 100);
}

// TEST 10 - Verify F03 preserves writeback and MESI states.
TEST(FaultInjectionTest, StaleReadDataIsolation) {
    CoherenceManager manager(
        2, 100, {FaultType::StaleReadData}
    );

    manager.write(0, 0, 500);

    int value = manager.read(1, 0);

    const auto* line0 =
        manager.getCache(0).findLine(0);

    const auto* line1 =
        manager.getCache(1).findLine(0);

    ASSERT_NE(line0, nullptr);
    ASSERT_NE(line1, nullptr);

    EXPECT_EQ(line0->state, MESIState::Shared);
    EXPECT_EQ(line1->state, MESIState::Shared);

    EXPECT_EQ(line0->data, 500);
    EXPECT_EQ(line1->data, 100);

    EXPECT_EQ(value, 100);
    EXPECT_EQ(manager.readMemory(0), 500);
}

// TEST 11 - Verify F03 does not activate when data values match.
TEST(FaultInjectionTest, StaleReadDataNotActivated) {
    CoherenceManager manager(
        2, 100, {FaultType::StaleReadData}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 100});
    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_FALSE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 0);
    EXPECT_FALSE(executor.hasViolations());
}

// TEST 12 - Verify fault configurations remain instance-specific.
TEST(FaultInjectionTest, IndependentFaultConfigurations) {
    CoherenceManager faulty(
        2, 100, {FaultType::SkipInvalidation}
    );

    CoherenceManager normal(2, 100);

    VerifiedExecutor faultyExecutor(faulty, 2, 100);
    VerifiedExecutor normalExecutor(normal, 2, 100);

    std::vector<MemoryOperation> workload = {
        {0, Operation::Read, 0, 0},
        {1, Operation::Read, 0, 0},
        {0, Operation::Write, 0, 500}
    };

    faultyExecutor.executeWorkload(workload);
    normalExecutor.executeWorkload(workload);

    EXPECT_TRUE(faulty.wasFaultActivated());
    EXPECT_TRUE(faultyExecutor.hasViolations());

    EXPECT_FALSE(normal.wasFaultActivated());
    EXPECT_FALSE(normalExecutor.hasViolations());
}
// TEST 13 - Verify F04 activation and independent detection.
TEST(FaultInjectionTest, SkipWritebackDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipWriteback}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_FALSE(manager.wasFaultActivated());

    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());
    EXPECT_FALSE(record.violations.empty());
    EXPECT_FALSE(record.dataViolations.empty());
    EXPECT_TRUE(record.transitionViolations.empty());
}

// TEST 14 - Verify F04 preserves cache data but leaves memory stale.
TEST(FaultInjectionTest, SkipWritebackIsolation) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipWriteback}
    );

    manager.write(0, 0, 500);

    int value = manager.read(1, 0);

    const auto* line0 =
        manager.getCache(0).findLine(0);

    const auto* line1 =
        manager.getCache(1).findLine(0);

    ASSERT_NE(line0, nullptr);
    ASSERT_NE(line1, nullptr);

    EXPECT_EQ(line0->state, MESIState::Shared);
    EXPECT_EQ(line1->state, MESIState::Shared);

    EXPECT_EQ(line0->data, 500);
    EXPECT_EQ(line1->data, 500);

    EXPECT_EQ(value, 500);
    EXPECT_EQ(manager.readMemory(0), 100);

    EXPECT_EQ(
        manager.getCoherenceStatistics().writebackCount,
        0
    );
}

// TEST 15 - Verify F04 activation can be masked by identical data.
TEST(FaultInjectionTest, SkipWritebackMaskedActivation) {
    CoherenceManager manager(
        2, 100, {FaultType::SkipWriteback}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 100});
    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_EQ(manager.readMemory(0), 100);
}

// TEST 16 - Verify F05 is detected by requester transition checking.
TEST(FaultInjectionTest, IncorrectRequesterStateDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::IncorrectRequesterState}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());

    EXPECT_TRUE(record.violations.empty());
    EXPECT_TRUE(record.dataViolations.empty());
    EXPECT_FALSE(record.transitionViolations.empty());

    EXPECT_EQ(
        record.transitionViolations.front().type,
        TransitionViolationType::IncorrectRequesterState
    );
}

// TEST 17 - Verify F05 corrupts requester state without corrupting data.
TEST(FaultInjectionTest, IncorrectRequesterStateIsolation) {
    CoherenceManager manager(
        2, 100, {FaultType::IncorrectRequesterState}
    );

    int value = manager.read(0, 0);

    const auto* line =
        manager.getCache(0).findLine(0);

    ASSERT_NE(line, nullptr);

    EXPECT_EQ(line->state, MESIState::Shared);
    EXPECT_EQ(line->data, 100);

    EXPECT_EQ(value, 100);
    EXPECT_EQ(manager.readMemory(0), 100);

    EXPECT_EQ(
        manager.getTransactionHistory().back().action,
        CoherenceAction::BusRd
    );
}

// TEST 18 - Verify F05 does not activate on a write-only workload.
TEST(FaultInjectionTest, IncorrectRequesterStateNotActivated) {
    CoherenceManager manager(
        2, 100, {FaultType::IncorrectRequesterState}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 500});
    executor.execute({1, Operation::Write, 0, 800});

    EXPECT_FALSE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 0);

    EXPECT_FALSE(executor.hasViolations());
}

// TEST 19 - Verify F06 is detected by bus action verification.
TEST(FaultInjectionTest, IncorrectBusActionDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::IncorrectBusAction}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_FALSE(manager.wasFaultActivated());

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());

    EXPECT_TRUE(record.violations.empty());
    EXPECT_TRUE(record.dataViolations.empty());
    EXPECT_FALSE(record.transitionViolations.empty());

    EXPECT_EQ(
        record.transitionViolations.front().type,
        TransitionViolationType::IncorrectBusAction
    );
}

// TEST 20 - Verify F06 corrupts metadata without changing cache behaviour.
TEST(FaultInjectionTest, IncorrectBusActionIsolation) {
    CoherenceManager manager(
        2, 100, {FaultType::IncorrectBusAction}
    );

    manager.read(0, 0);
    manager.read(1, 0);
    manager.write(0, 0, 500);

    const auto* line0 =
        manager.getCache(0).findLine(0);

    const auto* line1 =
        manager.getCache(1).findLine(0);

    ASSERT_NE(line0, nullptr);
    ASSERT_NE(line1, nullptr);

    EXPECT_EQ(line0->state, MESIState::Modified);
    EXPECT_EQ(line1->state, MESIState::Invalid);
    EXPECT_EQ(line0->data, 500);

    EXPECT_EQ(
        manager.getTransactionHistory().back().action,
        CoherenceAction::BusRdX
    );

    const auto& statistics =
        manager.getCoherenceStatistics();

    EXPECT_EQ(statistics.busUpgrCount, 1);
    EXPECT_EQ(statistics.busRdXCount, 0);
}

// TEST 21 - Verify F06 does not activate without a BusUpgr operation.
TEST(FaultInjectionTest, IncorrectBusActionNotActivated) {
    CoherenceManager manager(
        2, 100, {FaultType::IncorrectBusAction}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 500});
    executor.execute({0, Operation::Write, 0, 800});

    EXPECT_FALSE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 0);

    EXPECT_FALSE(executor.hasViolations());
}
// TEST 22 - Verify F07 activation and independent detection.
TEST(FaultInjectionTest, MissingInvalidationMetadataDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::MissingInvalidationMetadata}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_FALSE(executor.hasViolations());
    EXPECT_FALSE(manager.wasFaultActivated());

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());
    EXPECT_TRUE(record.violations.empty());
    EXPECT_TRUE(record.dataViolations.empty());

    ASSERT_FALSE(record.transitionViolations.empty());

    EXPECT_EQ(
        record.transitionViolations.front().type,
        TransitionViolationType::IncorrectInvalidationList
    );
}

// TEST 23 - Verify F07 preserves actual invalidation behaviour.
TEST(FaultInjectionTest, MissingInvalidationMetadataIsolation) {
    CoherenceManager manager(
        2, 100, {FaultType::MissingInvalidationMetadata}
    );

    manager.read(0, 0);
    manager.read(1, 0);
    manager.write(0, 0, 500);

    const auto* line0 =
        manager.getCache(0).findLine(0);

    const auto* line1 =
        manager.getCache(1).findLine(0);

    ASSERT_NE(line0, nullptr);
    ASSERT_NE(line1, nullptr);

    EXPECT_EQ(line0->state, MESIState::Modified);
    EXPECT_EQ(line1->state, MESIState::Invalid);
    EXPECT_EQ(line0->data, 500);

    const auto& transaction =
        manager.getTransactionHistory().back();

    EXPECT_TRUE(transaction.invalidatedCores.empty());

    EXPECT_EQ(
        manager.getCoherenceStatistics().invalidationCount,
        1
    );

    EXPECT_EQ(manager.getFaultActivationCount(), 1);
}

// TEST 24 - Verify F07 counts multiple omitted metadata entries.
TEST(FaultInjectionTest, MultipleMissingInvalidationEntries) {
    CoherenceManager manager(
        4, 100, {FaultType::MissingInvalidationMetadata}
    );

    VerifiedExecutor executor(manager, 4, 100);

    for (std::size_t core = 0; core < 4; ++core) {
        executor.execute({
            core, Operation::Read, 0, 0
        });
    }

    EXPECT_FALSE(executor.hasViolations());

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_EQ(manager.getFaultActivationCount(), 3);

    EXPECT_EQ(
        manager.getCoherenceStatistics().invalidationCount,
        3
    );

    EXPECT_TRUE(
        manager.getTransactionHistory()
            .back().invalidatedCores.empty()
    );

    EXPECT_TRUE(executor.hasViolations());

    for (std::size_t core = 1; core < 4; ++core) {
        const auto* line =
            manager.getCache(core).findLine(0);

        ASSERT_NE(line, nullptr);
        EXPECT_EQ(line->state, MESIState::Invalid);
    }
}

// TEST 25 - Verify F07 does not activate without remote invalidation.
TEST(FaultInjectionTest, MissingInvalidationMetadataNotActivated) {
    CoherenceManager manager(
        2, 100, {FaultType::MissingInvalidationMetadata}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_FALSE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 0);

    EXPECT_FALSE(executor.hasViolations());
}

// TEST 26 - Verify F08 is detected immediately after a write.
TEST(FaultInjectionTest, CorruptWriteDataDetected) {
    CoherenceManager manager(
        2, 100, {FaultType::CorruptWriteData}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());
    EXPECT_TRUE(record.violations.empty());
    EXPECT_TRUE(record.transitionViolations.empty());

    ASSERT_FALSE(record.dataViolations.empty());

    EXPECT_EQ(
        record.dataViolations.front().type,
        DataViolationType::AuthoritativeValueMismatch
    );

    EXPECT_EQ(
        record.dataViolations.front().expectedValue,
        500
    );

    EXPECT_EQ(
        record.dataViolations.front().actualValue,
        501
    );
}

// TEST 27 - Verify F08 corrupts data without corrupting MESI state.
TEST(FaultInjectionTest, CorruptWriteDataIsolation) {
    CoherenceManager manager(
        2, 100, {FaultType::CorruptWriteData}
    );

    manager.write(0, 0, 500);

    const auto* line =
        manager.getCache(0).findLine(0);

    ASSERT_NE(line, nullptr);

    EXPECT_EQ(line->state, MESIState::Modified);
    EXPECT_EQ(line->data, 501);
    EXPECT_EQ(manager.readMemory(0), 100);

    EXPECT_EQ(
        manager.getTransactionHistory().back().action,
        CoherenceAction::BusRdX
    );
}

// TEST 28 - Verify F08 also affects write hits without bus transactions.
TEST(FaultInjectionTest, CorruptWriteDataOnWriteHit) {
    CoherenceManager manager(
        2, 100, {FaultType::CorruptWriteData}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Write, 0, 500});

    std::size_t transactionCount =
        manager.getTransactionHistory().size();

    executor.execute({0, Operation::Write, 0, 800});

    EXPECT_EQ(manager.getFaultActivationCount(), 2);

    EXPECT_EQ(
        manager.getTransactionHistory().size(),
        transactionCount
    );

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_FALSE(record.passed());
    EXPECT_FALSE(record.dataViolations.empty());
    EXPECT_TRUE(record.transitionViolations.empty());

    const auto* line =
        manager.getCache(0).findLine(0);

    ASSERT_NE(line, nullptr);
    EXPECT_EQ(line->data, 801);
}

// TEST 29 - Verify F08 does not activate on read-only workloads.
TEST(FaultInjectionTest, CorruptWriteDataNotActivated) {
    CoherenceManager manager(
        2, 100, {FaultType::CorruptWriteData}
    );

    VerifiedExecutor executor(manager, 2, 100);

    executor.execute({0, Operation::Read, 0, 0});
    executor.execute({1, Operation::Read, 0, 0});

    EXPECT_FALSE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 0);

    EXPECT_FALSE(executor.hasViolations());
}

// TEST 30 - Verify F08 can be detected on a single-core processor.
TEST(FaultInjectionTest, CorruptWriteDataSingleCore) {
    CoherenceManager manager(
        1, 100, {FaultType::CorruptWriteData}
    );

    VerifiedExecutor executor(manager, 1, 100);

    executor.execute({0, Operation::Write, 0, 500});

    EXPECT_TRUE(manager.wasFaultActivated());
    EXPECT_EQ(manager.getFaultActivationCount(), 1);

    EXPECT_TRUE(executor.hasViolations());

    const auto& record =
        executor.getVerificationHistory().back();

    EXPECT_TRUE(record.violations.empty());
    EXPECT_FALSE(record.dataViolations.empty());
    EXPECT_TRUE(record.transitionViolations.empty());
}
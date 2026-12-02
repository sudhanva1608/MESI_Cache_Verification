#include <gtest/gtest.h>
#include <stdexcept>

#include "../../src/verification/state_signature.h"
#include "../../src/coherence/coherence_manager.h"

// TEST 1 — Deterministic signatures
TEST(StateSignatureTest, GeneratesDeterministicSignature) {

    CoherenceManager manager(2);
    ReferenceModel reference;

    std::set<int> addresses = {100};
    std::vector<std::size_t> positions = {0, 0};

    auto first = StateSignature::generate(
        manager, reference, addresses, positions
    );

    auto second = StateSignature::generate(
        manager, reference, addresses, positions
    );

    EXPECT_EQ(first, second);
}

// TEST 2-  Different execution positions
TEST(StateSignatureTest, DistinguishesExecutionPositions) {

    CoherenceManager manager(2);
    ReferenceModel reference;

    std::set<int> addresses = {100};

    auto first = StateSignature::generate(
        manager, reference, addresses, {2, 1}
    );

    auto second = StateSignature::generate(
        manager, reference, addresses, {1, 2}
    );

    EXPECT_NE(first, second);
}

// TEST 3 - Different refernce model values
TEST(StateSignatureTest, DistinguishesReferenceValues) {

    CoherenceManager manager(2);

    ReferenceModel referenceA;
    ReferenceModel referenceB;

    referenceA.write(100, 500);
    referenceB.write(100, 800);

    auto first = StateSignature::generate(
        manager, referenceA, {100}, {0, 0}
    );

    auto second = StateSignature::generate(
        manager, referenceB, {100}, {0, 0}
    );

    EXPECT_NE(first, second);
}

// TEST 4 - Different cache states
TEST(StateSignatureTest, DistinguishesCacheStates) {

    CoherenceManager managerA(2);
    CoherenceManager managerB(2);

    ReferenceModel reference;

    managerA.read(0, 100);

    auto first = StateSignature::generate(
        managerA, reference, {100}, {0, 0}
    );

    auto second = StateSignature::generate(
        managerB, reference, {100}, {0, 0}
    );

    EXPECT_NE(first, second);
}

// TEST 5 - Two equivalent execution paths
TEST(StateSignatureTest, IdentifiesEquivalentPaths) {

    CoherenceManager managerA(2);
    CoherenceManager managerB(2);

    ReferenceModel referenceA;
    ReferenceModel referenceB;

    // Schedule A
    managerA.write(0, 100, 500);
    managerA.write(1, 200, 800);

    referenceA.write(100, 500);
    referenceA.write(200, 800);

    // Schedule B
    managerB.write(1, 200, 800);
    managerB.write(0, 100, 500);

    referenceB.write(200, 800);
    referenceB.write(100, 500);

    auto first = StateSignature::generate(
        managerA, referenceA, {100, 200}, {1, 1}
    );

    auto second = StateSignature::generate(
        managerB, referenceB, {100, 200}, {1, 1}
    );

    EXPECT_EQ(first, second);
}

// TEST 6 - Invalid positions
TEST(StateSignatureTest, RejectsInvalidPositionCount) {

    CoherenceManager manager(2);
    ReferenceModel reference;

    EXPECT_THROW(
        StateSignature::generate(
            manager, reference, {100}, {0}
        ),
        std::invalid_argument
    );
}

// TEST 7 - Distinguish valid cache value
TEST(StateSignatureTest, DistinguishesCacheData) {

    CoherenceManager managerA(2);
    CoherenceManager managerB(2);

    ReferenceModel reference;

    managerA.write(0, 100, 500);
    managerB.write(0, 100, 800);

    auto first = StateSignature::generate(
        managerA, reference, {100}, {1, 0}
    );

    auto second = StateSignature::generate(
        managerB, reference, {100}, {1, 0}
    );

    EXPECT_NE(first, second);
}

// TEST 8 — Distinguish main memory values
TEST(StateSignatureTest, DistinguishesMemoryValues) {

    CoherenceManager managerA(2, 100);
    CoherenceManager managerB(2, 200);

    ReferenceModel reference;

    auto first = StateSignature::generate(
        managerA, reference, {0}, {0, 0}
    );

    auto second = StateSignature::generate(
        managerB, reference, {0}, {0, 0}
    );

    EXPECT_NE(first, second);
}

// TEST 9 - Invalid cache lines are normalised
TEST(StateSignatureTest, NormalizesInvalidCacheLines) {

    CoherenceManager managerA(2);
    CoherenceManager managerB(2);

    ReferenceModel reference;

    managerA.write(0, 100, 500);
    managerA.write(1, 100, 800);

    managerB.write(1, 100, 800);

    reference.write(100, 800);

    auto first = StateSignature::generate(
        managerA, reference, {100}, {1, 1}
    );

    auto second = StateSignature::generate(
        managerB, reference, {100}, {1, 1}
    );

    EXPECT_EQ(first, second);
}
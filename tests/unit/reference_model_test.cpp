#include <gtest/gtest.h>

#include "../../src/verification/reference_model.h"


TEST(ReferenceModelTest, DefaultInitialization) {

    ReferenceModel reference;

    EXPECT_EQ(reference.read(0), 0);
}


TEST(ReferenceModelTest, CustomInitialization) {

    ReferenceModel reference(500);

    EXPECT_EQ(reference.read(0), 500);
    EXPECT_EQ(reference.read(100), 0);
}


TEST(ReferenceModelTest, ReadsUnwrittenAddress) {

    ReferenceModel reference;

    EXPECT_EQ(reference.read(64), 0);
    EXPECT_EQ(reference.read(128), 0);
}


TEST(ReferenceModelTest, WriteThenRead) {

    ReferenceModel reference;

    reference.write(100, 500);

    EXPECT_EQ(reference.read(100), 500);
}


TEST(ReferenceModelTest, OverwritesExistingValue) {

    ReferenceModel reference;

    reference.write(100, 500);
    reference.write(100, 800);

    EXPECT_EQ(reference.read(100), 800);
}


TEST(ReferenceModelTest, IndependentAddresses) {

    ReferenceModel reference;

    reference.write(100, 500);
    reference.write(200, 800);
    reference.write(100, 900);

    EXPECT_EQ(reference.read(100), 900);
    EXPECT_EQ(reference.read(200), 800);
}
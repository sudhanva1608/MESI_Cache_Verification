#include "reference_model.h"

ReferenceModel::ReferenceModel(int initialMemoryValue) {
    expectedMemory[0] = initialMemoryValue;
}

void ReferenceModel::write(int address, int value) {
    expectedMemory[address] = value;
}

int ReferenceModel::read(int address) const {
    auto it = expectedMemory.find(address);
    if (it != expectedMemory.end()) {
        return it->second;
    }
    return 0;
}
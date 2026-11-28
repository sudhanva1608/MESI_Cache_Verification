#ifndef MEMORY_OPERATION_H
#define MEMORY_OPERATION_H

#include <cstddef>
#include "../coherence/mesi_state.h"

struct MemoryOperation {
    std::size_t coreId;
    Operation operation;
    int address;
    int value = 0;
};

#endif

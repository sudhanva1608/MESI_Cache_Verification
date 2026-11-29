#ifndef CACHE_SNAPSHOT_H
#define CACHE_SNAPSHOT_H

#include <cstddef>
#include <vector>

#include "../coherence/mesi_state.h"

struct CacheLineSnapshot {
    std::size_t coreId;
    MESIState state;
    int data;
};

struct AddressSnapshot {
    int address;
    int memoryValue;
    std::vector<CacheLineSnapshot> cacheLines;
};

#endif
#include "cache_snapshot.h"
#include "../coherence/coherence_manager.h"

AddressSnapshot captureSnapshot(
    const CoherenceManager& manager,
    std::size_t coreCount,
    int address
) {
    AddressSnapshot snapshot;
    snapshot.address = address;
    snapshot.memoryValue = manager.readMemory(address);

    for (std::size_t i = 0; i < coreCount; ++i) {
        const CacheLine* line =
            manager.getCache(i).findLine(address);
        if (line == nullptr)
            continue;
        snapshot.cacheLines.push_back({
            i,
            line->state,
            line->data
        });
    }
    return snapshot;
}
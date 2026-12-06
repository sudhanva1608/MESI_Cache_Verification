
#include "coherence_manager.h"

#include <stdexcept>

CoherenceManager::CoherenceManager(
    std::size_t coreCount,
    int initialMemoryValue,
    FaultConfiguration faultConfig
) : caches(coreCount),
    coreStatistics(coreCount),
    faultInjector(faultConfig) {

    if (coreCount == 0) {
        throw std::invalid_argument(
            "CoherenceManager requires at least one core"
        );
    }

    memory.write(0, initialMemoryValue);
}

void CoherenceManager::validateCoreId(
    std::size_t coreId
) const {
    if (coreId >= caches.size()) {
        throw std::out_of_range("Invalid CPU core ID");
    }
}

int CoherenceManager::readMemory() const {
    return readMemory(0);
}

int CoherenceManager::readMemory(int address) const {
    return memory.read(address);
}

const Cache& CoherenceManager::getCache(
    std::size_t coreId
) const {
    validateCoreId(coreId);
    return caches[coreId];
}

// Backward-compatible read.
int CoherenceManager::read(std::size_t coreId) {
    return read(coreId, 0);
}

// Address-based read.
int CoherenceManager::read(
    std::size_t coreId,
    int address
) {
    validateCoreId(coreId);

    CacheLine& requesterLine =
        caches[coreId].getLine(address);

    MESIState stateBefore = requesterLine.state;
    int dataBefore = requesterLine.data;

    // Cache hit.
if (requesterLine.state != MESIState::Invalid) {

    coreStatistics[coreId].readHits++;

    return requesterLine.data;
}

coreStatistics[coreId].readMisses++;
    bool sharedCopyExists = false;
	    int latestData = memory.read(address);

    std::vector<CacheStateChange> affectedCores;

    // Check other cores for the requested address.
    for (std::size_t i = 0; i < caches.size(); i++) {
        if (i == coreId) {
            continue;
        }

        const CacheLine* otherLinePtr =
            caches[i].findLine(address);

        if (otherLinePtr == nullptr ||
            !otherLinePtr->isValid()) {
            continue;
        }

        CacheLine& otherLine =
            caches[i].getLine(address);

       if (otherLine.state == MESIState::Modified) {

    int memoryData = memory.read(address);
    int ownerData = otherLine.data;

    latestData = ownerData;

    // F03 - Supply stale memory data to the requester.
    if (memoryData != ownerData &&
        faultInjector.shouldInject(
            FaultType::StaleReadData)) {

        latestData = memoryData;
    }


    // F04 - Skip dirty-data writeback.
    if (!faultInjector.shouldInject(
        FaultType::SkipWriteback)) {
        memory.write(address, ownerData);
        coherenceStatistics.writebackCount++;
    }

    MESIState otherStateBefore = otherLine.state;

    // F02 - Skip Modified-to-Shared downgrade.
    if (!faultInjector.shouldInject(
                FaultType::SkipDowngrade)) {

            otherLine.state = MESIState::Shared;

            affectedCores.push_back({
                i,
                otherStateBefore,
                otherLine.state
            });
        }

        sharedCopyExists = true;
        break;
    }

        if (otherLine.state == MESIState::Exclusive) {
            latestData = otherLine.data;

            MESIState otherStateBefore = otherLine.state;
            otherLine.state = MESIState::Shared;

            affectedCores.push_back({
                i,
                otherStateBefore,
                otherLine.state
            });

            sharedCopyExists = true;
            break;
        }

        if (otherLine.state == MESIState::Shared) {
            latestData = otherLine.data;
            sharedCopyExists = true;
        }
    }

    requesterLine.data = latestData;

    requesterLine.state = sharedCopyExists
        ? MESIState::Shared
        : MESIState::Exclusive;

    // F05 - Incorrectly assign Shared instead of Exclusive.
    if (requesterLine.state == MESIState::Exclusive &&
        faultInjector.shouldInject(
            FaultType::IncorrectRequesterState)) {

        requesterLine.state = MESIState::Shared;
    }   
    affectedCores.push_back({
        coreId,
        stateBefore,
        requesterLine.state
    });

    transactionHistory.push_back({
        nextSequenceNumber++,
        coreId,
        address,
        CoherenceAction::BusRd,
        stateBefore,
        requesterLine.state,
        dataBefore,
        requesterLine.data,
        {},
        affectedCores
    });
    coherenceStatistics.busRdCount++;

    return requesterLine.data;
}

// Backward-compatible write.
void CoherenceManager::write(
    std::size_t coreId,
    int value
) {
    write(coreId, 0, value);
}

// Address-based write.
void CoherenceManager::write(
    std::size_t coreId,
    int address,
    int value
) {
    validateCoreId(coreId);

    CacheLine& requesterLine =
        caches[coreId].getLine(address);
    if (requesterLine.state == MESIState::Invalid) {

    coreStatistics[coreId].writeMisses++;

} else {

    coreStatistics[coreId].writeHits++;
}

    MESIState stateBefore = requesterLine.state;
    int dataBefore = requesterLine.data;

    CoherenceAction action = CoherenceAction::None;

    std::vector<std::size_t> invalidatedCores;
    std::vector<CacheStateChange> affectedCores;

    switch (requesterLine.state) {
        case MESIState::Invalid:
            action = CoherenceAction::BusRdX;
            break;

        case MESIState::Shared:
            action = CoherenceAction::BusUpgr;
            break;

        case MESIState::Exclusive:
        case MESIState::Modified:
            action = CoherenceAction::None;
            break;
    }

    // Invalidate copies of this address only.
    if (action == CoherenceAction::BusRdX ||
        action == CoherenceAction::BusUpgr) {

        for (std::size_t i = 0; i < caches.size(); i++) {
            if (i == coreId) {
                continue;
            }

            const CacheLine* otherLinePtr =
                caches[i].findLine(address);

            if (otherLinePtr == nullptr ||
                !otherLinePtr->isValid()) {
                continue;
            }

            CacheLine& otherLine =
                caches[i].getLine(address);

            MESIState otherStateBefore = otherLine.state;
            // F01 - Skip actual remote cache invalidation.
            if (faultInjector.shouldInject(
                FaultType::SkipInvalidation)) {
                continue;
            }
            
            // F07 - Omit invalidation metadata.
            if (!faultInjector.shouldInject(
                    FaultType::MissingInvalidationMetadata)) {
                invalidatedCores.push_back(i);
            }

            otherLine.state = MESIState::Invalid;
            coherenceStatistics.invalidationCount++;

            affectedCores.push_back({
                i,
                otherStateBefore,
                otherLine.state
            });
        }
    }

    requesterLine.data = value;
    // F08 - Corrupt the stored value by flipping its lowest bit.
    if (faultInjector.shouldInject(
            FaultType::CorruptWriteData)) {

        requesterLine.data ^= 1;
    }

    requesterLine.state = MESIState::Modified;

    affectedCores.push_back({
        coreId,
        stateBefore,
        requesterLine.state
    });

    if (action != CoherenceAction::None) {
        CoherenceAction recordedAction = action;
    // F06 - Record incorrect bus action metadata.
        if (action == CoherenceAction::BusUpgr &&
            faultInjector.shouldInject(
                FaultType::IncorrectBusAction)) {

            recordedAction = CoherenceAction::BusRdX;
        }
        transactionHistory.push_back({
            nextSequenceNumber++,
            coreId,
            address,
            recordedAction,
            stateBefore,
            requesterLine.state,
            dataBefore,
            requesterLine.data,
            invalidatedCores,
            affectedCores
        });
        if (action == CoherenceAction::BusRdX) {
            coherenceStatistics.busRdXCount++;
        } else if (action == CoherenceAction::BusUpgr) {
            coherenceStatistics.busUpgrCount++;
        }
    }
}

const std::vector<BusTransaction>&
CoherenceManager::getTransactionHistory() const {
    return transactionHistory;
}
const CacheStatistics&
CoherenceManager::getCoreStatistics(
    std::size_t coreId
) const {

    validateCoreId(coreId);

    return coreStatistics[coreId];
}

CacheStatistics
CoherenceManager::getTotalStatistics() const {

    CacheStatistics total;

    for (const auto& stats : coreStatistics) {

        total.readHits += stats.readHits;
        total.readMisses += stats.readMisses;

        total.writeHits += stats.writeHits;
        total.writeMisses += stats.writeMisses;
    }

    return total;
}
const CoherenceStatistics&
CoherenceManager::getCoherenceStatistics() const {
    return coherenceStatistics;
}
std::size_t CoherenceManager::getCoreCount() const {
    return caches.size();
}

std::size_t
CoherenceManager::getFaultActivationCount() const {
    return faultInjector.getActivationCount();
}

bool CoherenceManager::wasFaultActivated() const {
    return faultInjector.wasActivated();
}

FaultType CoherenceManager::getFaultType() const {
    return faultInjector.getFaultType();
}
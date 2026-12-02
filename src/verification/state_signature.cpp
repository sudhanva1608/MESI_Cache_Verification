#include "state_signature.h"
#include "cache_snapshot.h"
#include "../coherence/coherence_manager.h"

#include <sstream>
#include <stdexcept>

std::string StateSignature::generate(
    const CoherenceManager& manager,
    const ReferenceModel& reference,
    const std::set<int>& addresses,
    const std::vector<std::size_t>& positions
) {

    if (positions.size() != manager.getCoreCount()) {
        throw std::invalid_argument(
            "Positions must match core count"
        );
    }

    std::ostringstream signature;

    signature << "P:";

    for (std::size_t position : positions) {
        signature << position << ",";
    }

    signature << ";";
    for (int address : addresses) {

        AddressSnapshot snapshot =
            captureSnapshot(
                manager,
                manager.getCoreCount(),
                address
            );
        signature << "A:" << address << ";";
        signature << "M:" << snapshot.memoryValue << ";";
        signature << "R:" << reference.read(address) << ";";
        
        for (std::size_t coreId = 0;
     coreId < manager.getCoreCount(); ++coreId) {
        MESIState state = MESIState::Invalid;
        int data = 0;
        for (const auto& line : snapshot.cacheLines) {

            if (line.coreId == coreId) {
                state = line.state;
                if (state != MESIState::Invalid) {
                    data = line.data;
                }
                break;
            }
        }

        signature << "C:"
                << coreId << ","
                << static_cast<int>(state) << ","
                << data << ";";
    }
    }
    return signature.str();
}
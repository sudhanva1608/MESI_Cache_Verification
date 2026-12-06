#ifndef FAULT_INJECTOR_H
#define FAULT_INJECTOR_H

#include <cstddef>

#include "fault_configuration.h"

class FaultInjector {
private:
    FaultConfiguration configuration;
    std::size_t activationCount = 0;

public:
    explicit FaultInjector(
        FaultConfiguration config = {}
    ) : configuration(config) {}

    bool shouldInject(FaultType type) {
        if (type == FaultType::None ||
            configuration.type != type) {
            return false;
        }
        ++activationCount;
        return true;
    }

    std::size_t getActivationCount() const {
        return activationCount;
    }

    bool wasActivated() const {
        return activationCount > 0;
    }

    FaultType getFaultType() const {
        return configuration.type;
    }
};

#endif
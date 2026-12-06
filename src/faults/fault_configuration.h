#ifndef FAULT_CONFIGURATION_H
#define FAULT_CONFIGURATION_H

#include "fault_type.h"

struct FaultConfiguration {
    FaultType type = FaultType::None;
};

#endif
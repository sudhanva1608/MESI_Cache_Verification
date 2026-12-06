#ifndef CHECKER_MASK_H
#define CHECKER_MASK_H

#include <cstdint>

using CheckerMask = std::uint8_t;

namespace CheckerMasks {

    constexpr CheckerMask None       = 0b000;
    constexpr CheckerMask Invariant  = 0b001;
    constexpr CheckerMask Data       = 0b010;
    constexpr CheckerMask Transition = 0b100;

    constexpr CheckerMask All =
        Invariant | Data | Transition;
}

inline bool hasDetection(
    CheckerMask detected,
    CheckerMask enabled
) {
    return (detected & enabled) != 0;
}

#endif
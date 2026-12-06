#ifndef FAULT_TYPE_H
#define FAULT_TYPE_H

enum class FaultType {
    None,
    SkipInvalidation,
    SkipDowngrade,
    StaleReadData,
    SkipWriteback,
    IncorrectRequesterState,
    IncorrectBusAction,
    MissingInvalidationMetadata,
    CorruptWriteData
};

#endif
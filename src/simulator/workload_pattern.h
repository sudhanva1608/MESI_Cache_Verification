#ifndef WORKLOAD_PATTERN_H
#define WORKLOAD_PATTERN_H

enum class WorkloadPattern {
    Random,
    ReadIntensive,
    WriteIntensive,
    Hotspot,
    PrivateAddress,
    PingPong
};

#endif

# Verification Overhead Benchmark Environment

## Experiment Date

December 9, 2026

## Hardware Environment

- Processor: AMD Ryzen 5 5600H with Radeon Graphics
- Architecture: x86_64
- Physical cores: 6
- Logical processors: 12
- Threads per core: 2
- WSL-visible memory: 7.4 GiB
- Swap space: 2.0 GiB

## Software Environment

- Operating system: Ubuntu 24.04.4 LTS
- Virtualization environment: WSL2
- Kernel: 6.6.87.2-microsoft-standard-WSL2
- C++ compiler: GCC 13.3.0
- Compiler path: /usr/bin/c++
- CMake: 3.28.3
- Python: 3.12.3
- Matplotlib: 3.11.2
- NumPy: 2.5.5

## Build Configuration

- Build directory: build-release/
- Build type: Release
- Compiler flags: -O3 -DNDEBUG

## Source Control

- Branch: feature/mesi-simulator
- Base revision:
  25496ea6e42867b29324d7a38080fe1e3de915c8

The benchmark implementation was developed on top
of this revision before being committed.

## Experimental Limitations

The simulator executes scheduled memory operations
rather than physically concurrent CPU threads.

Measured execution times represent software
simulation and verification costs, not physical
cache or memory-access latency.

Timing measurements may vary due to operating
system scheduling, CPU frequency, thermal conditions,
background processes and virtualization overhead.

The environment was recorded after benchmark execution.
CPU frequency, temperature and background system load
were not continuously monitored during measurements.

Identical workloads and scheduling seeds support
functional reproducibility, but execution times
are not expected to be byte-for-byte reproducible.

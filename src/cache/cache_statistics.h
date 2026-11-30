#ifndef CACHE_STATISTICS_H
#define CACHE_STATISTICS_H

#include <cstddef>

struct CacheStatistics {

    std::size_t readHits = 0;
    std::size_t readMisses = 0;

    std::size_t writeHits = 0;
    std::size_t writeMisses = 0;

    std::size_t totalReads() const {
        return readHits + readMisses;
    }

    std::size_t totalWrites() const {
        return writeHits + writeMisses;
    }

    std::size_t totalHits() const {
        return readHits + writeHits;
    }

    std::size_t totalMisses() const {
        return readMisses + writeMisses;
    }

    std::size_t totalAccesses() const {
        return totalHits() + totalMisses();
    }

    double hitRate() const {

        if (totalAccesses() == 0) {
            return 0.0;
        }

        return static_cast<double>(totalHits())
            / totalAccesses();
    }

    double missRate() const {

        if (totalAccesses() == 0) {
            return 0.0;
        }

        return static_cast<double>(totalMisses())
            / totalAccesses();
    }
};

#endif

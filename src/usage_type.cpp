module;

#include <cstdint>

export module UsageType;

export inline uint64_t sectorsToBytes(uint64_t sectors) { return sectors << 9; }

export struct UsageType {
    static UsageType fromSectors(uint64_t sectors, uint64_t fragmented) {
        return {sectorsToBytes(sectors), sectorsToBytes(fragmented)};
    }

    uint64_t data = 0;
    uint64_t fragmented = 0;
};

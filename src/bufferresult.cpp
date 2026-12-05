module;

#include <cstdint>
#include <vector>

export module BufferResult;

export struct BufferResult {
    std::vector<uint8_t> bytes;
    int error = 0;
};

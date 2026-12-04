#pragma once

#include <cstdint>
#include <vector>

struct BufferResult {
    std::vector<uint8_t> bytes;
    int error = 0;
};

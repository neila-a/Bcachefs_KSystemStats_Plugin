#pragma once

#include <cstdint>
#include <expected>
#include <vector>

#include <QDebug>

#include "device_usage.h"

class FsUsage {
public:
    std::expected<void, int> query(int fd);

    friend QDebug& operator<<(QDebug& debug, const FsUsage& usage);

private:
    std::expected<void, int> queryAccountingTotals(int fd);

    uint64_t m_size = 0;
    uint64_t m_used = 0;
    uint64_t m_free = 0;
    uint64_t m_cached = 0;
    uint64_t m_pendingReconcile = 0;
    std::vector<DeviceUsage> m_devices;
};

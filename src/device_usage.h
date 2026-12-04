#pragma once

#include <cstdint>
#include <expected>

#include <QDebug>
#include <QString>

#include "usage_type.h"

class DeviceUsage {
public:
    static std::expected<DeviceUsage, int> query(int fd, uint64_t index,
        const QString& devdir);

    friend QDebug& operator<<(QDebug& debug, const DeviceUsage& device);

private:
    QString m_label;
    QString m_dev;
    uint64_t m_index = 0;
    uint32_t m_usePercent = 0;
    uint64_t m_capacity = 0;
    UsageType m_free;
    UsageType m_journal;
    UsageType m_btree;
    UsageType m_user;
    UsageType m_cached;
    UsageType m_needDiscard;
};

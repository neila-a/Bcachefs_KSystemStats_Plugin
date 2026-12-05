module;

#include <algorithm>
#include <cerrno>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include "bcachefs_ioctl_bridge.h"
#include "buffer_result.h"
#include <cstdint>
#include <expected>
#include <QDebug>
#include <QString>

export module DeviceUsage;
import UsageType;

using DevUsageHeader = bcachefs_io_bridge_dev_usage_v2;
using DevUsageType = bcachefs_io_bridge_dev_usage_type;

BufferResult queryDevUsage(int fd, uint64_t dev) {
    constexpr uint32_t TypeCount = BCACHEFS_IOCTL_BRIDGE_DATA_NR;
    std::vector<uint8_t> bytes(sizeof(DevUsageHeader) + TypeCount * sizeof(DevUsageType), 0);
    auto* arg = reinterpret_cast<DevUsageHeader*>(bytes.data());
    arg->dev = dev;
    arg->flags = BCACHEFS_IOCTL_BRIDGE_BY_INDEX;
    arg->nr_data_types = static_cast<uint8_t>(TypeCount);

    if (bcachefs_ioctl_query_dev_usage_v2(fd, arg) == 0)
        return { std::move(bytes), 0 };

    return { {}, -errno };
}

bool dataTypeIsEmpty(uint32_t type) {
    switch (type) {
    case BCACHEFS_IOCTL_BRIDGE_DATA_FREE:
    case BCACHEFS_IOCTL_BRIDGE_DATA_NEED_GC_GENS:
    case BCACHEFS_IOCTL_BRIDGE_DATA_NEED_DISCARD:
        return true;
    default:
        return false;
    }
}

bool dataTypeIsHidden(uint32_t type) {
    switch (type) {
    case BCACHEFS_IOCTL_BRIDGE_DATA_SB:
    case BCACHEFS_IOCTL_BRIDGE_DATA_JOURNAL:
        return true;
    default:
        return false;
    }
}

export class DeviceUsage {
public:
    static std::expected<DeviceUsage, int> query(int fd, uint64_t index,
        const QString& devdir) {
        BufferResult result = queryDevUsage(fd, index);
        if (result.error)
            return std::unexpected(result.error);

        const auto* usage = reinterpret_cast<const DevUsageHeader*>(result.bytes.data());
        const auto* types = reinterpret_cast<const DevUsageType*>(
            result.bytes.data() + sizeof(DevUsageHeader));
        const uint32_t nrTypes = std::min<uint32_t>(
            usage->nr_data_types, BCACHEFS_IOCTL_BRIDGE_DATA_NR);

        DeviceUsage out;
        out.m_index = index;
        out.m_dev = QFileInfo(devdir + QStringLiteral("/block")).symLinkTarget();
        out.m_dev = QFileInfo(out.m_dev).fileName();
        QFile labelFile(devdir + QStringLiteral("/label"));
        if (labelFile.open(QIODevice::ReadOnly)) {
            out.m_label = QString::fromUtf8(labelFile.readAll()).trimmed();
            labelFile.close();
        }
        if (out.m_label.isEmpty() || out.m_label == QStringLiteral("none"))
            out.m_label = QStringLiteral("(no label)");
        out.m_capacity = sectorsToBytes(usage->nr_buckets * usage->bucket_size);

        uint64_t usedBuckets = 0;
        for (uint32_t i = 0; i < nrTypes; ++i)
            if (!dataTypeIsEmpty(i) && !dataTypeIsHidden(i))
                usedBuckets += types[i].buckets;
        out.m_usePercent = usage->nr_buckets
            ? static_cast<uint32_t>(usedBuckets * 100 / usage->nr_buckets) : 0;

        struct FieldMapping {
            uint32_t type;
            UsageType DeviceUsage::* field;
        };
        const FieldMapping fields[] = {
            { BCACHEFS_IOCTL_BRIDGE_DATA_FREE, &DeviceUsage::m_free },
            { BCACHEFS_IOCTL_BRIDGE_DATA_JOURNAL, &DeviceUsage::m_journal },
            { BCACHEFS_IOCTL_BRIDGE_DATA_BTREE, &DeviceUsage::m_btree },
            { BCACHEFS_IOCTL_BRIDGE_DATA_USER, &DeviceUsage::m_user },
            { BCACHEFS_IOCTL_BRIDGE_DATA_CACHED, &DeviceUsage::m_cached },
            { BCACHEFS_IOCTL_BRIDGE_DATA_NEED_DISCARD, &DeviceUsage::m_needDiscard },
        };

        for (const FieldMapping& mapping : fields) {
            if (mapping.type >= nrTypes)
                continue;
            const DevUsageType& type = types[mapping.type];
            out.*(mapping.field) = UsageType::fromSectors(
                dataTypeIsEmpty(mapping.type) ? type.buckets * usage->bucket_size : type.sectors,
                type.fragmented);
        }

        return out;
    }

    friend QDebug& operator<<(QDebug& debug, const DeviceUsage& device) {
        QDebugStateSaver saver(debug);
        debug.nospace()
            << device.m_label << " (device_" << device.m_index << "): "
            << device.m_dev << ' ' << device.m_usePercent << "%\n"
            << "\tfree: " << device.m_free << '\n'
            << "\tjournal: " << device.m_journal << '\n'
            << "\tbtree: " << device.m_btree << '\n'
            << "\tuser: " << device.m_user << '\n'
            << "\tcached: " << device.m_cached << '\n'
            << "\tneed_discard: " << device.m_needDiscard << '\n'
            << "\tcapacity: data=" << static_cast<qulonglong>(device.m_capacity);
        return debug;
    }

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

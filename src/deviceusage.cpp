module;

#include "bcachefs_ioctl_bridge.h"
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QString>

#include <KLocalizedString>

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <utility>

export module DeviceUsage;
import UsageType;
import BufferResult;

using DevUsageHeader = bcachefs_io_bridge_dev_usage_v2;
using DevUsageType = bcachefs_io_bridge_dev_usage_type;

BufferResult queryDevUsage(int fd, uint64_t dev) {
    constexpr uint32_t TypeCount = BCACHEFS_IOCTL_BRIDGE_DATA_NR;
    std::vector<uint8_t> bytes(
        sizeof(DevUsageHeader) + TypeCount * sizeof(DevUsageType), 0);
    auto* arg = reinterpret_cast<DevUsageHeader*>(bytes.data());
    arg->dev = dev;
    arg->flags = BCACHEFS_IOCTL_BRIDGE_BY_INDEX;
    arg->nr_data_types = static_cast<uint8_t>(TypeCount);

    if (bcachefs_ioctl_query_dev_usage_v2(fd, arg) == 0) {
        return {std::move(bytes), 0};
    }

    return {{}, -errno};
    // arg 是 bytes 的访问器，无需 delete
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

export struct DeviceUsage {
    DeviceUsage(int fd, uint64_t deviceIndex, const QString& devdir)
        : index(deviceIndex) {
        BufferResult result = queryDevUsage(fd, deviceIndex);
        if (result.error) {
            error = result.error;
            return;
        }

        const auto* usage =
            reinterpret_cast<const DevUsageHeader*>(result.bytes.data());
        const auto* types = reinterpret_cast<const DevUsageType*>(
            result.bytes.data() + sizeof(DevUsageHeader));
        const uint32_t nrTypes = std::min<uint32_t>(
            usage->nr_data_types, BCACHEFS_IOCTL_BRIDGE_DATA_NR);

        dev = QFileInfo(devdir + QStringLiteral("/block")).symLinkTarget();
        dev = QFileInfo(dev).fileName();
        QFile labelFile(devdir + QStringLiteral("/label"));
        if (labelFile.open(QIODevice::ReadOnly)) {
            label = QString::fromUtf8(labelFile.readAll()).trimmed();
            labelFile.close();
        }
        if (label.isEmpty() || label == QStringLiteral("none"))
            label = i18n("(no label)");
        capacity = sectorsToBytes(usage->nr_buckets * usage->bucket_size);

        uint64_t usedBuckets = 0;
        for (uint32_t i = 0; i < nrTypes; ++i)
            if (!dataTypeIsEmpty(i) && !dataTypeIsHidden(i))
                usedBuckets += types[i].buckets;
        usePercent =
            usage->nr_buckets
                ? static_cast<uint32_t>(usedBuckets * 100 / usage->nr_buckets)
                : 0;

        auto usageFor = [&](uint32_t type) {
            if (type >= nrTypes)
                return UsageType{};
            const DevUsageType& t = types[type];
            return UsageType::fromSectors(dataTypeIsEmpty(type)
                                              ? t.buckets * usage->bucket_size
                                              : t.sectors,
                                          t.fragmented);
        };
        free = usageFor(BCACHEFS_IOCTL_BRIDGE_DATA_FREE);
        journal = usageFor(BCACHEFS_IOCTL_BRIDGE_DATA_JOURNAL);
        btree = usageFor(BCACHEFS_IOCTL_BRIDGE_DATA_BTREE);
        user = usageFor(BCACHEFS_IOCTL_BRIDGE_DATA_USER);
        cached = usageFor(BCACHEFS_IOCTL_BRIDGE_DATA_CACHED);
        needDiscard = usageFor(BCACHEFS_IOCTL_BRIDGE_DATA_NEED_DISCARD);

        delete usage;
        delete types;
    }

    QString label;
    QString dev;
    uint64_t index = 0;
    uint32_t usePercent = 0;
    uint64_t capacity = 0;
    UsageType free;
    UsageType journal;
    UsageType btree;
    UsageType user;
    UsageType cached;
    UsageType needDiscard;
    int error = 0;
};

module;

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <QDir>
#include <QFileInfo>
#include <QString>
#include "bcachefs_ioctl_bridge.h"
#include "buffer_result.h"
#include <cstdint>
#include <expected>
#include <vector>
#include <QDebug>

export module FsUsage;
import DeviceUsage;
import UsageType;

using AccountingHeader = bcachefs_io_bridge_query_accounting_v2;

constexpr uint32_t AccountingTypesMask =
(1U << BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_PERSISTENT_RESERVED) |
(1U << BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_REPLICAS) |
(1U << BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_REBALANCE_WORK) |
(1U << BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_RECONCILE_WORK);
constexpr uint32_t MaxAccountingU64s = 1U << 20;
constexpr size_t U64Size = sizeof(uint64_t);

BufferResult queryAccounting(int fd) {
    uint32_t u64s = 128;

    for (;;) {
        std::vector<uint8_t> bytes(sizeof(AccountingHeader) + u64s * U64Size, 0);
        auto* arg = reinterpret_cast<AccountingHeader*>(bytes.data());
        arg->accounting_u64s = u64s;
        arg->accounting_types_mask = AccountingTypesMask;

        if (bcachefs_ioctl_query_accounting_v2(fd, arg) == 0)
            return { std::move(bytes), 0 };

        const int err = errno;
        if (err == ERANGE && u64s < MaxAccountingU64s) {
            u64s *= 2;
            continue;
        }
        return { {}, -err };
    }
}

export class FsUsage {
public:
    std::expected<void, int> query(int fd) {
        *this = FsUsage{};
        if (auto result = queryAccountingTotals(fd); !result)
            return std::unexpected(result.error());

        bcachefs_io_bridge_fs_sysfs_path path{};
        if (bcachefs_ioctl_get_fs_sysfs_path(fd, &path) < 0)
            return std::unexpected(-errno);
        if (path.len == 0 || path.len >= sizeof(path.name))
            return std::unexpected(-EINVAL);
        path.name[path.len] = '\0';

        const QString sysfsPath = QStringLiteral("/sys/fs/") +
            QString::fromUtf8(reinterpret_cast<const char*>(path.name));
        const QDir sysfsDir(sysfsPath);
        for (const QFileInfo& entry :
            sysfsDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            const QString name = entry.fileName();
            if (!name.startsWith(QStringLiteral("dev-")))
                continue;

            bool ok = false;
            const uint64_t index = name.mid(4).toULongLong(&ok);
            if (!ok)
                continue;

            const QString devdir = entry.absoluteFilePath();
            if (!QFileInfo::exists(devdir + QStringLiteral("/block")))
                continue;

            auto device = DeviceUsage::query(fd, index, devdir);
            if (!device)
                return std::unexpected(device.error());
            m_devices.push_back(std::move(*device));
        }
        return {};
    }

    friend QDebug& operator<<(QDebug& debug, const FsUsage& usage) {
        QDebugStateSaver saver(debug);
        debug.nospace()
            << "  Size: " << static_cast<qulonglong>(usage.m_size) << '\n'
            << "  Used: " << static_cast<qulonglong>(usage.m_used) << '\n'
            << "  Free: " << static_cast<qulonglong>(usage.m_free) << '\n'
            << "  cached: " << static_cast<qulonglong>(usage.m_cached) << '\n'
            << "  Pending_reconcile: "
            << static_cast<qulonglong>(usage.m_pendingReconcile);

        for (const DeviceUsage& device : usage.m_devices)
            debug << '\n' << device;
        return debug;
    }

private:
    std::expected<void, int> queryAccountingTotals(int fd) {
        BufferResult result = queryAccounting(fd);
        if (result.error)
            return std::unexpected(result.error);

        const auto* arg = reinterpret_cast<const AccountingHeader*>(result.bytes.data());
        m_size = sectorsToBytes(arg->capacity);
        m_used = sectorsToBytes(arg->used);
        m_free = sectorsToBytes(arg->free[0]);

        const uint8_t* base = result.bytes.data() + sizeof(AccountingHeader);
        const size_t bufferBytes = result.bytes.size() - sizeof(AccountingHeader);
        const size_t usedBytes = std::min<size_t>(arg->accounting_u64s * U64Size, bufferBytes);

        for (size_t offset = 0;
            offset + BCACHEFS_IOCTL_BRIDGE_BKEY_SIZE <= usedBytes;) {
            const uint8_t u64s = base[offset];
            const size_t entryBytes = static_cast<size_t>(u64s) * U64Size;
            if (u64s < BCACHEFS_IOCTL_BRIDGE_BKEY_U64S ||
                entryBytes > usedBytes - offset)
                break;

            std::array<uint8_t, BCACHEFS_IOCTL_BRIDGE_BPOS_SIZE> raw{};
            std::memcpy(raw.data(),
                base + offset + BCACHEFS_IOCTL_BRIDGE_BKEY_POS_OFFSET, raw.size());
            std::reverse(raw.begin(), raw.end());

            if (u64s > BCACHEFS_IOCTL_BRIDGE_BKEY_U64S &&
                entryBytes >= BCACHEFS_IOCTL_BRIDGE_BKEY_VAL_OFFSET + U64Size) {
                uint64_t value = 0;
                std::memcpy(&value,
                    base + offset + BCACHEFS_IOCTL_BRIDGE_BKEY_VAL_OFFSET, U64Size);

                if (raw[0] == BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_REPLICAS &&
                    raw[1] == BCACHEFS_IOCTL_BRIDGE_DATA_CACHED)
                    m_cached += sectorsToBytes(value);
                else if (raw[0] == BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_RECONCILE_WORK)
                    m_pendingReconcile += sectorsToBytes(value);
            }

            offset += entryBytes;
        }

        return {};
    }

    uint64_t m_size = 0;
    uint64_t m_used = 0;
    uint64_t m_free = 0;
    uint64_t m_cached = 0;
    uint64_t m_pendingReconcile = 0;
    std::vector<DeviceUsage> m_devices;
};

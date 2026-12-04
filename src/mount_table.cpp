#include "mount_table.h"

#include <mntent.h>

#include <cstring>

#include <QDir>

static int getPathLength(const QString& path) {
    return path.split(QDir::separator()).length();
}

MountTable::MountTable()
    : m_handle(setmntent("/proc/mounts", "r")) {
}

MountTable::~MountTable() {
    if (m_handle)
        endmntent(m_handle);
}

QHash<QString, QString> MountTable::bcachefsMounts() const {
    QHash<QString, QString> mounts;
    if (!m_handle)
        return mounts;

    mntent* entry = nullptr;
    while ((entry = getmntent(m_handle)) != nullptr) {
        if (strcmp(entry->mnt_type, "bcachefs") != 0)
            continue;

        const QString device = entry->mnt_fsname;
        const QString mountpoint = entry->mnt_dir;
        const auto it = mounts.constFind(device);
        if (it == mounts.constEnd()) {
            mounts.insert(device, mountpoint);
            continue;
        }
        // 一个设备挂载到了两个挂载点时，总是记录更靠近根的挂载点
        // （主要用于处理 /nix/store）。
        if (getPathLength(*it) > getPathLength(mountpoint))
            mounts.insert(device, mountpoint);
    }
    return mounts;
}

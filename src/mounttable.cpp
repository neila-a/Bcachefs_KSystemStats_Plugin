module;

#include <QDir>
#include <QHash>
#include <QString>
#include <cstring>
#include <mntent.h>

export module MountTable;

int getPathLength(const QString& path) {
    return path.split(QDir::separator()).length();
}

export struct MountTable : public QHash<QString, QString> {
    MountTable() {
        FILE* handle = setmntent("/proc/mounts", "r");
        if (!handle)
            return;

        valid = true;
        mntent* entry = nullptr;
        while ((entry = getmntent(handle)) != nullptr) {
            if (strcmp(entry->mnt_type, "bcachefs") != 0)
                continue;

            const QString device = entry->mnt_fsname;
            const QString mountpoint = entry->mnt_dir;
            const auto it = constFind(device);
            if (it == constEnd()) {
                insert(device, mountpoint);
                continue;
            }
            // 一个设备挂载到了两个挂载点时，总是记录更靠近根的挂载点
            // （主要用于处理 /nix/store）。
            if (getPathLength(*it) > getPathLength(mountpoint))
                insert(device, mountpoint);
            delete entry;
        }
        endmntent(handle);
        delete handle;
    }

    bool valid = false;
};

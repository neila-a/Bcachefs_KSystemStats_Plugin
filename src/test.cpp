#include <mntent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstring>

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QUuid>

#include "bcachefs_ioctl_bridge.h"

int getPathLength(const QString& path) {
    return path.split(QDir::separator()).length();
}

int main() {
    mntent* currentMntent;
    FILE* mountfile = setmntent("/proc/mounts", "r");
    if (!mountfile) return ENOENT;

    QHash<
        QString, // 设备
        QString // 挂载点
    > bcachefsMounts;
    while (currentMntent = getmntent(mountfile))
        if (strcmp(currentMntent->mnt_type, "bcachefs") == 0) {
            const QString device = currentMntent->mnt_fsname;
            const QString thisMountpoint = currentMntent->mnt_dir;
            if (bcachefsMounts.contains(device)) {
                // 一个设备挂载到了两个挂载点
                // 主要用于处理 /nix/store

                const QString thatMountpoint = bcachefsMounts[device];
                if (getPathLength(thatMountpoint) > getPathLength(thisMountpoint))
                    // 总是记录更靠近根的挂载点
                    bcachefsMounts[device] = thisMountpoint;
            } else
                bcachefsMounts[device] = thisMountpoint;
        }

    endmntent(mountfile);
    qDebug() << bcachefsMounts.values();


    for (const QString &mountpoint : bcachefsMounts.values()) {
        const QByteArray path = QFile::encodeName(mountpoint);
        const int fd = open(path.constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (fd < 0) {
            qWarning() << "open" << mountpoint << "failed:" << strerror(errno);
            continue;
        }

        unsigned char uuid[BCACHEFS_IOCTL_BRIDGE_UUID_SIZE] = {};
        if (bcachefs_ioctl_query_uuid(fd, uuid) < 0) {
            qWarning() << "BCH_IOCTL_QUERY_UUID on" << mountpoint
                       << "failed:" << strerror(errno);
        } else {
            const QByteArray uuidBytes(reinterpret_cast<const char *>(uuid), sizeof(uuid));
            qDebug() << mountpoint << "UUID:" << QUuid::fromRfc4122(uuidBytes).toString();
        }

        close(fd);
    }

    return 0;
}

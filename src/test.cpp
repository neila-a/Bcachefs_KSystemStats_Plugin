#include <cerrno>
#include <cstring>
#include <fcntl.h>

#include <QDebug>
#include <QFile>
#include <QHash>
#include <QString>

#include "fs_usage.h"
#include "mount_table.h"
#include "scoped_fd.h"

int main() {
    MountTable mounts;
    if (!mounts.isValid())
        return ENOENT;

    const QHash<QString, QString> bcachefsMounts = mounts.bcachefsMounts();
    for (const QString& mountpoint : bcachefsMounts.values()) {
        const QByteArray path = QFile::encodeName(mountpoint);
        ScopedFd fd(open(path.constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
        if (!fd.isValid()) {
            qWarning() << "open" << mountpoint << "failed:" << std::strerror(errno);
            continue;
        }

        FsUsage usage;
        const auto result = usage.query(fd.get());
        if (!result) {
            qWarning() << "query" << mountpoint << "failed:"
                << std::strerror(-result.error());
            continue;
        }

        QDebug debug = qDebug();
        debug.nospace();
        debug << "Mountpoint: " << mountpoint << '\n' << usage;
    }

    return 0;
}

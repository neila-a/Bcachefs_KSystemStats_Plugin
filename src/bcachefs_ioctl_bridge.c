#include "bcachefs_ioctl_bridge.h"

#include <linux/fs.h>
#include <stddef.h>
#include <sys/ioctl.h>

#include <bcachefs_ioctl.h>

int bcachefs_ioctl_get_fs_sysfs_path(
    int fd, struct bcachefs_io_bridge_fs_sysfs_path* path) {
    return ioctl(fd, FS_IOC_GETFSSYSFSPATH, (struct fs_sysfs_path*)path);
}

int bcachefs_ioctl_query_accounting_v2(
    int fd, struct bcachefs_io_bridge_query_accounting_v2* arg) {
    return ioctl(fd, BCH_IOCTL_QUERY_ACCOUNTING_v2,
                 (struct bch_ioctl_query_accounting_v2*)arg);
}

int bcachefs_ioctl_query_dev_usage_v2(
    int fd, struct bcachefs_io_bridge_dev_usage_v2* arg) {
    return ioctl(fd, BCH_IOCTL_DEV_USAGE_V2,
                 (struct bch_ioctl_dev_usage_v2*)arg);
}

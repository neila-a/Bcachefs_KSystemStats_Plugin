#include "bcachefs_ioctl_bridge.h"

#include <string.h>
#include <sys/ioctl.h>

#include <bcachefs_ioctl.h>

int bcachefs_ioctl_query_uuid(int fd, unsigned char uuid[BCACHEFS_IOCTL_BRIDGE_UUID_SIZE]) {
    struct bch_ioctl_query_uuid info = { 0 };
    const int ret = ioctl(fd, BCH_IOCTL_QUERY_UUID, &info);
    memcpy(uuid, &info.uuid, sizeof(info.uuid));
    return ret;
}

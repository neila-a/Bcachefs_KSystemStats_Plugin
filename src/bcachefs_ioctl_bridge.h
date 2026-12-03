#ifndef BCACHEFS_IOCTL_BRIDGE_H
#define BCACHEFS_IOCTL_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

#define BCACHEFS_IOCTL_BRIDGE_UUID_SIZE 16

int bcachefs_ioctl_query_uuid(int fd, unsigned char uuid[BCACHEFS_IOCTL_BRIDGE_UUID_SIZE]);

#ifdef __cplusplus
}
#endif

#endif

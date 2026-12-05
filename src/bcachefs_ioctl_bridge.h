#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BCACHEFS_IOCTL_BRIDGE_NAME_SIZE 128
#define BCACHEFS_IOCTL_BRIDGE_QUERY_ACCOUNTING_FREE_NR 8
#define BCACHEFS_IOCTL_BRIDGE_BY_INDEX (1U << 4)

#define BCACHEFS_IOCTL_BRIDGE_DATA_FREE 0U
#define BCACHEFS_IOCTL_BRIDGE_DATA_SB 1U
#define BCACHEFS_IOCTL_BRIDGE_DATA_JOURNAL 2U
#define BCACHEFS_IOCTL_BRIDGE_DATA_BTREE 3U
#define BCACHEFS_IOCTL_BRIDGE_DATA_USER 4U
#define BCACHEFS_IOCTL_BRIDGE_DATA_CACHED 5U
#define BCACHEFS_IOCTL_BRIDGE_DATA_PARITY 6U
#define BCACHEFS_IOCTL_BRIDGE_DATA_STRIPE 7U
#define BCACHEFS_IOCTL_BRIDGE_DATA_NEED_GC_GENS 8U
#define BCACHEFS_IOCTL_BRIDGE_DATA_NEED_DISCARD 9U
#define BCACHEFS_IOCTL_BRIDGE_DATA_NR 12U

#define BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_PERSISTENT_RESERVED 1U
#define BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_REPLICAS 2U
#define BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_REBALANCE_WORK 7U
#define BCACHEFS_IOCTL_BRIDGE_DISK_ACCOUNTING_RECONCILE_WORK 9U

#define BCACHEFS_IOCTL_BRIDGE_BKEY_U64S 5U
#define BCACHEFS_IOCTL_BRIDGE_BKEY_SIZE 40U
#define BCACHEFS_IOCTL_BRIDGE_BPOS_SIZE 20U
#define BCACHEFS_IOCTL_BRIDGE_BKEY_POS_OFFSET 20U
#define BCACHEFS_IOCTL_BRIDGE_BKEY_VAL_OFFSET 40U

struct bcachefs_io_bridge_fs_sysfs_path {
    uint8_t len;
    uint8_t name[BCACHEFS_IOCTL_BRIDGE_NAME_SIZE];
};

struct bcachefs_io_bridge_query_accounting_v2 {
    uint64_t capacity;
    uint64_t used;
    uint64_t online_reserved;
    uint64_t free[BCACHEFS_IOCTL_BRIDGE_QUERY_ACCOUNTING_FREE_NR];
    uint64_t free_now[BCACHEFS_IOCTL_BRIDGE_QUERY_ACCOUNTING_FREE_NR];
    uint32_t accounting_u64s;
    uint32_t accounting_types_mask;
};

struct bcachefs_io_bridge_dev_usage_type {
    uint64_t buckets;
    uint64_t sectors;
    uint64_t fragmented;
};

struct bcachefs_io_bridge_dev_usage_v2 {
    uint64_t dev;
    uint32_t flags;
    uint8_t state;
    uint8_t nr_data_types;
    uint8_t pad[6];
    uint32_t bucket_size;
    uint64_t nr_buckets;
};

int bcachefs_ioctl_get_fs_sysfs_path(
    int fd, struct bcachefs_io_bridge_fs_sysfs_path* path);
int bcachefs_ioctl_query_accounting_v2(
    int fd, struct bcachefs_io_bridge_query_accounting_v2* arg);
int bcachefs_ioctl_query_dev_usage_v2(
    int fd, struct bcachefs_io_bridge_dev_usage_v2* arg);

#ifdef __cplusplus
}
#endif

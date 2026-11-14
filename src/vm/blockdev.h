#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

struct vdisk;

typedef struct blockdev {
    bool attached;
    bool read_only;
    char path[512];
    uint64_t size_bytes;
    uint32_t sector_size;
    uint64_t sector_count;
    struct vdisk *vdisk;
    int format;
} blockdev_t;

void blockdev_init(blockdev_t *d);
bool blockdev_attach(blockdev_t *d, const char *path, bool read_only);
/* Compatibility name retained while callers migrate to generic attachment. */
bool blockdev_attach_raw(blockdev_t *d, const char *path, bool read_only);
void blockdev_detach(blockdev_t *d);
bool blockdev_read(blockdev_t *d, uint64_t lba, uint32_t count, void *buf);
bool blockdev_write(blockdev_t *d, uint64_t lba, uint32_t count, const void *buf);

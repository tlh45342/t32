#include "vm/blockdev.h"
#include <vdisk.h>
#include <stdio.h>
#include <string.h>

#define BLOCKDEV_SECTOR_SIZE 512u

void blockdev_init(blockdev_t *d)
{
    if (!d) return;
    memset(d, 0, sizeof(*d));
    d->sector_size = BLOCKDEV_SECTOR_SIZE;
    d->format = VDISK_FMT_AUTO;
}

bool blockdev_attach(blockdev_t *d, const char *path, bool read_only)
{
    vdisk_t *disk = NULL;
    uint64_t size;

    if (!d || !path || !*path) return false;

    /* Detach an existing image before replacing it. */
    if (d->vdisk) blockdev_detach(d);

    if (vdisk_open(path, VDISK_FMT_AUTO, &disk) != 0 || !disk)
        return false;

    size = vdisk_get_size(disk);
    if (size == 0u || (size % BLOCKDEV_SECTOR_SIZE) != 0u) {
        vdisk_close(disk);
        return false;
    }

    blockdev_init(d);
    d->vdisk = disk;
    snprintf(d->path, sizeof(d->path), "%s", path);
    d->attached = true;
    d->read_only = read_only || !vdisk_is_writable(disk);
    d->size_bytes = size;
    d->sector_count = size / BLOCKDEV_SECTOR_SIZE;
    d->format = vdisk_get_format(disk);
    return true;
}

bool blockdev_attach_raw(blockdev_t *d, const char *path, bool read_only)
{
    return blockdev_attach(d, path, read_only);
}

void blockdev_detach(blockdev_t *d)
{
    if (!d) return;
    if (d->vdisk) vdisk_close(d->vdisk);
    blockdev_init(d);
}

bool blockdev_read(blockdev_t *d, uint64_t lba, uint32_t count, void *buf)
{
    uint64_t offset;
    size_t bytes;

    if (!d || !d->attached || !d->vdisk || !buf || count == 0u) return false;
    if (lba >= d->sector_count || (uint64_t)count > d->sector_count - lba) return false;
    offset = lba * (uint64_t)BLOCKDEV_SECTOR_SIZE;
    bytes = (size_t)count * BLOCKDEV_SECTOR_SIZE;
    return vdisk_read(d->vdisk, offset, buf, bytes) == 0;
}

bool blockdev_write(blockdev_t *d, uint64_t lba, uint32_t count, const void *buf)
{
    uint64_t offset;
    size_t bytes;

    if (!d || !d->attached || !d->vdisk || d->read_only || !buf || count == 0u) return false;
    if (lba >= d->sector_count || (uint64_t)count > d->sector_count - lba) return false;
    offset = lba * (uint64_t)BLOCKDEV_SECTOR_SIZE;
    bytes = (size_t)count * BLOCKDEV_SECTOR_SIZE;
    if (vdisk_write(d->vdisk, offset, buf, bytes) != 0) return false;
    return vdisk_flush(d->vdisk) == 0;
}

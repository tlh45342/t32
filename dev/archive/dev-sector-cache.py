from pathlib import Path
p=Path("O:/t32/vm/libt32vm/src/t32.c")
s=p.read_text()
anchor="    uint8_t disk_buffer[T32_DISK_SECTOR_SIZE];"
assert s.count(anchor)==1
s=s.replace(anchor,anchor+"""
    /* Per-machine clean read cache. Direct mapped, 128 x 512-byte sectors.
     * Cache is keyed by device and LBA; writes update on success.
     */
    uint8_t disk_cache_data[128][T32_DISK_SECTOR_SIZE];
    uint32_t disk_cache_lba[128];
    uint32_t disk_cache_device[128];
    bool disk_cache_valid[128];
    uint64_t disk_cache_hits;
    uint64_t disk_cache_misses;
""")
old="""    if (command == T32_DISK_COMMAND_READ) {
        if (vdisk_read(machine->disks[machine->disk_device], offset, machine->disk_buffer,
                       T32_DISK_SECTOR_SIZE) != 0)
            machine->disk_error = T32_DISK_ERROR_IO;
        return true;
    }

    if (command == T32_DISK_COMMAND_WRITE) {
        if (!machine->disk_writable[machine->disk_device] ||
            vdisk_write(machine->disks[machine->disk_device], offset, machine->disk_buffer,
                        T32_DISK_SECTOR_SIZE) != 0 ||
            vdisk_flush(machine->disks[machine->disk_device]) != 0)
            machine->disk_error = T32_DISK_ERROR_IO;
        return true;
    }"""
new="""    if (command == T32_DISK_COMMAND_READ) {
        uint32_t slot = machine->disk_lba % 128u;
        if (machine->disk_cache_valid[slot] &&
            machine->disk_cache_device[slot] == machine->disk_device &&
            machine->disk_cache_lba[slot] == machine->disk_lba) {
            memcpy(machine->disk_buffer, machine->disk_cache_data[slot],
                   T32_DISK_SECTOR_SIZE);
            machine->disk_cache_hits++;
            return true;
        }
        machine->disk_cache_misses++;
        if (vdisk_read(machine->disks[machine->disk_device], offset, machine->disk_buffer,
                       T32_DISK_SECTOR_SIZE) != 0) {
            machine->disk_error = T32_DISK_ERROR_IO;
            return true;
        }
        memcpy(machine->disk_cache_data[slot], machine->disk_buffer,
               T32_DISK_SECTOR_SIZE);
        machine->disk_cache_lba[slot] = machine->disk_lba;
        machine->disk_cache_device[slot] = machine->disk_device;
        machine->disk_cache_valid[slot] = true;
        return true;
    }

    if (command == T32_DISK_COMMAND_WRITE) {
        uint32_t slot = machine->disk_lba % 128u;
        if (!machine->disk_writable[machine->disk_device] ||
            vdisk_write(machine->disks[machine->disk_device], offset, machine->disk_buffer,
                        T32_DISK_SECTOR_SIZE) != 0 ||
            vdisk_flush(machine->disks[machine->disk_device]) != 0) {
            /* Conservative invalidation even if a partial write occurred. */
            machine->disk_cache_valid[slot] = false;
            machine->disk_error = T32_DISK_ERROR_IO;
            return true;
        }
        memcpy(machine->disk_cache_data[slot], machine->disk_buffer,
               T32_DISK_SECTOR_SIZE);
        machine->disk_cache_lba[slot] = machine->disk_lba;
        machine->disk_cache_device[slot] = machine->disk_device;
        machine->disk_cache_valid[slot] = true;
        return true;
    }"""
assert s.count(old)==1
s=s.replace(old,new)
p.write_text(s)
print("Sector cache installed in emulator; no guest ABI changes")

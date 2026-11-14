# T32 virtual disk read cache — first implementation

## Scope
Implemented in vm/libt32vm/src/t32.c, per t32_machine_t.
128 direct-mapped entries of 512 bytes (64 KiB). Keys include disk device
and LBA. No changes to guest ABI, EXT2 layout, or production disk images.

## Cache sizing and rationale (initial engineering estimate)
- **Capacity:** 128 sectors x 512 bytes = **65,536 bytes (64 KiB)** of
  cached payload per T32 VM instance, plus approximately 1.2 KiB of
  keys, validity flags and counters (subject to C structure padding).
- **Organization:** direct-mapped, slot = LBA modulo 128; each slot
  records both device number and LBA. The same-LBA sectors on different
  devices contend for a slot. This is not an LRU cache.
- **Why 128?** This is an intentionally modest starting guess, **not**
  a workload-derived optimum. A 4 KiB EXT2 block comprises eight
  512-byte sectors, so 128 entries can nominally hold 16 complete EXT2
  blocks if they do not conflict. That should provide some reuse for
  directory blocks, inode tables and metadata during repeated `ls`
  operations, while keeping memory cost small and implementation simple.
- **Caveat:** Because placement is direct-mapped, 64 KiB of capacity
  does not guarantee 16 arbitrary filesystem blocks remain resident;
  collisions may evict useful sectors. Cache hit/miss measurements are
  needed before arguing for 64, 128, 256 or more entries, or for a
  set-associative replacement policy.
- **Scope:** this is an **emulator-side sector cache**, not yet a guest
  EXT2 block cache. It reduces backend `vdisk_read` calls on hits, but
  the guest still performs its disk-controller operations and EXT2
  parsing. The cache is clean/read-through; writes remain synchronous.


Read: check cache, copy sector on hit, otherwise vdisk_read and populate.
Write: preserve existing vdisk_write + vdisk_flush behavior; on successful
write update the matching entry; on error invalidate the entry.
Detach/reattach: invalidate entries belonging to detached device.
No write-back cache: all writes are synchronous as before.

## Limitations and next step
Guest Blackjack/T32 getdents currently returns one directory entry per
syscall and repeats fs_load_inode + fs_load_block for each entry.
fs_load_inode loads a group descriptor block (8 sectors) plus inode sector;
fs_load_block reads 8 sectors. The host cache removes repeated backend
reads but not the guest instruction/MMIO overhead.

Follow-up: instrument cache hit/miss counters, then implement a small
guest EXT2 block/inode cache with correct invalidation on all write paths
and tests for directory enumeration. Compare instruction counts and disk
read counts on the same image before and after.

## Tests
make -C vm/libt32vm test PASS. Rebuild with make vm.
No running VM or production VHD modified.

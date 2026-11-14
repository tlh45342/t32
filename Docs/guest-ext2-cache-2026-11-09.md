# Blackjack/T32 guest EXT2 cache — implementation and measurements

## Capacity and rationale
- Guest EXT2 data cache: **32 blocks x 4096 bytes = 131,072 bytes (128 KiB)**.
- Direct-mapped by filesystem block modulo 32; read-through, clean only.
- Extra inode metadata cache: **32 inodes x 100 bytes = 3,200 bytes**, plus validity tags.
- Why 128 KiB? Deliberate first-pass engineering estimate (WAG), not an optimized figure. It can retain up to 32 noncolliding EXT2 blocks, enough for directory contents, group descriptors, bitmaps, inode-table blocks and small files during shell workloads. Direct-mapped conflicts reduce effective residency. Retune after instrumentation.
- Guest RAM data: 0x000C0000..0x000DFFFF; metadata 0x000E0000; inode snapshots 0x000E1000; inode tags 0x000E2000. These fit the current **1 MiB** default RAM. Future memory allocators must reserve this range.
- Emulator-side 64 KiB sector cache remains separate.

## Correctness
- fs_load_block preserves scratch buffer 0x3000 and caller ABI.
- Invalidated on EXT2 mount, before block writes, before inode-sector writes and on direct superblock updates.
- Inode cache invalidated before inode writes; reduces repeated inode-table and descriptor reads.
- All disk writes synchronous; no write-back.
- Failed block reads never mark a partial entry valid.

## Measured guest instruction counts
Headless CLI, 100k-instruction resolution, boot excluded from command instruction estimates:
| Command | Before | After | Reduction |
|---|---:|---:|---:|
| date | 300,000 | 300,000 | unchanged |
| ls | 1,000,000 | 800,000 | ~20% |
| ls -la | 2,800,000 | 1,800,000 | ~36% |

Example cached ls -la: 142 block hits, 23 misses since mount. Counters at guest RAM 0x000E0100 (hits) and 0x000E0104 (misses). These are cache accesses, not physical disk read counts. CLI wall times include fixed boot and extra instruction slices, not direct command latency.

## T32-runx
Increased scheduling slice from 100,000 to **200,000 instructions per 10 ms timer tick**. Nominal ceiling 20M instructions/sec; real performance depends on CPU, painting, and timers. Previously implemented color-run rendering reduces GDI draw calls. Build PASS; interactive latency and responsiveness remain unverified.

## Verification
- make kernel PASS.
- Isolated raw image build dev/build-cache-test.py PASS.
- tests/test_block_cache.py PASS (boot, ls -la, cache hits/misses).
- tests/test_cache_mutations.py PASS (mkdir /root/cacheprobe, list shows directory, rmdir, list shows removal).
- make vm PASS; make -C vm/libt32vm test PASS.
- make test-cache added.
- Production VM1/VM2 VHD and IMG images were not replaced, and running VMs were not stopped.

## Follow-up
Reserve cache range in future guest memory maps; test multi-block directories, eviction, write failures and remounts; consider batched getdents and avoiding full 4KiB copies; benchmark GUI wall time.

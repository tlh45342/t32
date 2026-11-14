# Blackjack/x86 status

## Boot-to-Kernel milestone — Phases 1–4

Phase 0 established the reality baseline: Guppy can construct the VMDK/GPT/EXT2 disk, the x86 BIOS boots it, and the same disk path works through libvdisk.

### Phase 1 — Boot Chain — PASS

The GPT-protective MBR contains only a 100-byte Stage-1 bootstrap in bytes 0..445. GPT partition 1 is `BIOSBOOT`, a raw partition at LBA 34..2047. Stage 1 reads the separate `stage2.bin` from the beginning of BIOSBOOT and transfers control to 0000:8000. Stage 1 contains no GPT or EXT2 parser.

### Phase 2 — Loader Disk Discovery — PASS

Stage 2 uses BIOS INT 13h AH=42h extended reads, validates the GPT header, scans GPT partition entries, and locates the partition named `BLACKJACK`. The filesystem start LBA is obtained from GPT metadata rather than compiled into the loader.

This phase exposed a real x86 BIOS gap: HDD INT 13h previously supported only the deliberately small AH=02h cylinder-0/head-0 CHS window. BIOS 0.0.12 adds an ATA-28-backed AH=42h Disk Address Packet read path so boot software can use arbitrary LBAs without bypassing the BIOS boundary.

### Phase 3 — Loader Filesystem — PASS

The `BLACKJACK` partition is EXT2 with 4096-byte blocks. Stage 2 contains a deliberately minimal read-only boot-time EXT2 reader. It validates the superblock, reads the first group descriptor/inode table, walks `/` to `boot`, and walks `/boot` to `kernel`. The kernel's disk sectors are not hard-coded.

Current bootstrap limits are intentional: 4096-byte EXT2 blocks, 128-byte inodes, boot/kernel inodes in the first inode-table block, and a kernel contained in one direct 4096-byte data block. These are loader milestone constraints, not a general filesystem API.

### Phase 4 — Kernel Entry — PASS

Guppy installs `kernel.bin` as the normal EXT2 file `/boot/kernel`. Stage 2 finds its inode, loads the first direct block to physical 0x10000, and transfers control to 1000:0000. The Phase-4 kernel prints its own banner and halts. Sandbox execution stops at CS:IP=1000:0022, proving execution reached the separate kernel image.

## Disk contract

```text
LBA 0            PMBR + Stage 1 (<=446 bytes)
LBA 1            primary GPT header
LBA 2..          primary GPT entries
LBA 34..2047     BIOSBOOT (raw Stage 2 payload)
LBA 2048..       BLACKJACK (EXT2)
                    /boot/kernel
                    /blackjack.txt
end               backup GPT
```

## Test entry points

```text
make test-phase1
make test-phase2
make test-phase3
make test-phase4
make test-boot
```

Repository root `make test-blackjack` builds the VM/firmware/Blackjack path and runs the aggregate Blackjack test.

## Stop point

Phases 1–4 are complete. Kernel console/runtime work, interrupts, timer, keyboard, paging, processes, and kernel-side filesystem services are intentionally not part of this milestone.

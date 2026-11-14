# T32 BIOS 0.0.7

T32 BIOS 0.0.7 performs the SIMPLE-FLAT disk bootstrap, constructs Bootinfo v0.2,
and exposes BIOS service ABI v0.1.

The BIOS executes at `0x00001000`, talks to disk0 through MMIO, finds
`BOOT.BIN`, builds Bootinfo at `0x00002000`, loads BOOT.BIN at `0x00010000`,
places the Bootinfo pointer in `r0`, and transfers control.

## Firmware boundary

```text
BIOS @ 0x00001000
  -> validate SIMPLE-FLAT v0.1
  -> discover RAM size
  -> build Bootinfo v0.2 @ 0x00002000
  -> load BOOT.BIN @ 0x00010000
  -> r0 = 0x00002000
  -> jump BOOT.BIN

BIOS service ABI v0.1
  0x00001008  disk_read(disk, LBA, destination)
```

`disk_read` copies exactly one 512-byte sector into caller-supplied guest RAM.
BOOT.BIN uses that service to locate and load `NEXT.BIN`; later stages therefore
do not need the raw disk-controller buffer protocol.

The exact Bootinfo and BIOS service contracts are defined in
`docs/abi/T32-BOOT-ABI.md`.

## End-to-end chain

```text
BIOS -> SIMPLE-FLAT -> BOOT.BIN -> BIOS disk_read -> NEXT.BIN
```

The BIOS validation creates real SIMPLE-FLAT images, checks missing/invalid media,
checks the BOOT-only failure case where `NEXT.BIN` is absent, installs both
BOOT.BIN and NEXT.BIN, and proves execution reaches the third stage.

The current `NEXT.BIN` milestone is linked from a Stage-3 assembly startup shim plus a `t32-cc` generated C `main()`; BIOS and BOOT require no changes for that transition.

## 0.0.9 EXT2 boot phase 3

BIOS 0.0.9 keeps the SIMPLE-FLAT v0.1 boot path and adds the first direct
whole-disk EXT2 boot path.  When DISK0 is the deterministic 4096-byte-block,
128-byte-inode Guppy fixture used by `exemplar/distro/monitor`, BIOS resolves
`/boot/kernel`, loads its direct data blocks at `0x00040000`, and calls it.
The phase deliberately does not yet support indirect EXT2 blocks, GPT, sparse
files, or inode groups beyond group 0.  Those limitations are explicit so the
first BIOS filesystem boot remains a small, auditable step.

The Monitor exemplar provides `make test-bios-ext2` for the end-to-end proof.

## EXT2 boot reader hardening (BIOS 0.0.10)

The BIOS EXT2 path remains deliberately read-only and boot-oriented. It now:

- resolves inodes across EXT2 block groups instead of assuming inode group 0;
- loads files through all 12 direct blocks plus the single-indirect block;
- copies only the inode file size, including a partial final block;
- bounds the single-indirect walk to 1024 entries for a 4096-byte block;
- validates directory `rec_len` alignment/minimum/bounds and `name_len` fit;
- fails closed on missing/zero block references, corrupt directory records,
  unsupported filesystem geometry, missing `/boot`, and missing `/boot/kernel`.

The boot policy is still `/boot/kernel` on a whole-disk EXT2 filesystem. GPT
partition discovery is intentionally a later layer and does not change the EXT2
reader itself.

`exemplar/distro/monitor` provides `make test-bios-ext2-hardening`. Its large
60,001-byte kernel places a required marker beyond the 12 direct 4096-byte
blocks, proving that successful execution depends on the single-indirect path.

## GPT + EXT2 boot (BIOS 0.0.12)

BIOS 0.0.12 keeps the existing SIMPLE-FLAT and whole-disk EXT2 paths and adds a
minimal GPT boot path.  A protective MBR and primary GPT header are validated,
the first populated GPT entry supplies the filesystem base LBA, and the same
read-only EXT2 loader then resolves `/boot/kernel`.  EXT2 block and inode reads
are relative to that filesystem base, so the filesystem reader itself is shared
between whole-disk and partitioned layouts.  The current GPT boot convention is
intentionally narrow: the bootable Linux filesystem is GPT entry #1 and its
first LBA must fit in the T32 32-bit disk-LBA interface.

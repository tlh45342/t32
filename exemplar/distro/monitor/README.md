# T32 Monitor

`monitor` is the small diagnostic exemplar distro for T32.

It intentionally remains separate from Blackjack. Monitor is the
machine-development environment for hardware probes, raw disk I/O, GPT/EXT2
investigation, RTC/interrupt diagnostics, and later other VM hardware tests.
Blackjack remains the operating-system/distro lineage.

Current boot path:

    embedded BIOS -> BOOT.BIN -> NEXT.BIN (monitor.bin)

Build with `make`, validate the complete boot path with `make test`, and launch
interactively with `make run`. The image is `build/monitor.img`.

This is intentionally primitive. Later, the same monitor executable can also
become a Blackjack program such as `/bin/monitor`.

## EXT2 boot-path fixture (0.0.5)

`make` now also uses Guppy to create `build/ext2.img`, a deterministic 16 MiB
whole-disk EXT2 image. It contains `/boot/boot.bin` and `/boot/kernel`. For phase 2,
`/boot/kernel` is a tiny independently linked T32 payload at `0x00040000` that
prints `EXT2 KERNEL LOAD TEST` and returns to MONITOR.

The normal `make run` keeps the known-good SIMPLE-FLAT monitor image as DISK0 and
attaches the EXT2 fixture as DISK1.  In MONITOR:

    disk type 0
    disk type 1
    ext2 info 1
    ext2 boot 1

The expected classification is SIMPLE-FLAT for DISK0 and EXT2 for DISK1.  The
EXT2 probe validates the superblock, reads group-0 metadata, resolves root inode
2, finds `boot`, then finds `kernel`. `ext2 boot 1` reads the kernel inode direct
blocks, loads the file at `0x00040000`, calls it, and verifies that it returns.

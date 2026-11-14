# T32 MONITOR 0.0.5

Primitive interactive T32 monitor loaded at `0x00020000`.

0.0.5 extends the read-only EXT2 boot-path probe into the first real file loader while preserving the existing
SIMPLE-FLAT commands and raw multi-disk diagnostics.

Storage commands now include:

    disk
    disk info N
    disk read N LBA
    disk type N
    ext2 info N
    ext2 boot N

`disk type N` recognizes SIMPLE-FLAT, whole-disk EXT2, or unknown media.
`ext2 info N` validates the EXT2 superblock, reports the basic geometry, reads
the group descriptor/inode table, starts at root inode 2, resolves `boot`, then
resolves `kernel`. `ext2 boot N` resolves the same path, reads the kernel inode,
loads direct data blocks into the application slot at `0x00040000`, and calls it.
The phase-2 Guppy fixture contains a tiny independently linked kernel payload
that prints `EXT2 KERNEL LOAD TEST` and returns to MONITOR.

The phase-2 reader is intentionally narrow: 512-byte logical sectors, whole-disk
EXT2, filesystem blocks up to 4096 bytes, and the deterministic Guppy fixture.
It is a boot-path probe, not a general filesystem implementation.

Build and test:

    make
    make test

The Monitor exemplar distro creates the EXT2 fixture with Guppy and attaches it
as DISK1 while retaining the known-good SIMPLE-FLAT boot image on DISK0.

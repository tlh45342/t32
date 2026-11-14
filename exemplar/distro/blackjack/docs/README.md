# Blackjack/x86

Blackjack is the x86 exemplar operating-system project. The current milestone is the deliberately small but real Boot-to-Kernel chain.

## Current boot architecture

```text
x86 BIOS 0.0.12
    |
    v
GPT-protective MBR / Stage 1
    |
    v
BIOSBOOT raw partition / Stage 2
    |
    +-- BIOS INT 13h AH=42h
    +-- GPT -> partition named BLACKJACK
    +-- minimal read-only EXT2
    +-- /boot/kernel
    |
    v
flat kernel loaded at physical 0x10000
    |
    v
1000:0000
```

Stage 1 is intentionally tiny and knows only how to load Stage 2. Stage 2 owns disk discovery and boot-time filesystem knowledge. The kernel is a normal file in EXT2; its sectors are not compiled into Stage 1 or Stage 2.

The development image is a 32 MiB flat VMDK built by Guppy. GPT partition 1 is the raw `BIOSBOOT` area (LBA 34..2047); partition 2 is the EXT2 `BLACKJACK` root filesystem beginning at LBA 2048.

## Build and test

From this directory:

```text
make
make test-phase1
make test-phase2
make test-phase3
make test-phase4
make test-boot
```

`make test-boot` proves the complete BIOS -> Stage 1 -> Stage 2 -> GPT -> EXT2 -> `/boot/kernel` -> kernel-entry path. Phase 3 also reopens the finished image through a fresh Guppy process and compares `/boot/kernel` with the locally built `kernel.bin`.

See `STATUS.md` for the exact milestone contract and intentionally deferred capabilities.

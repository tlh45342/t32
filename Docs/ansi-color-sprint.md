# T32 ANSI color framebuffer — 2026-11-09

## Contract
Text remains 80x25 bytes at 0x90000000. A parallel 2000-byte
attribute plane starts at 0x90008000, one byte per character.
Bits 0..3 foreground, 4..7 background. Default 0x07.
The disk controller stays at 0x90001000; the attribute address
must never overlap any existing MMIO region.

libt32vm owns the attribute plane, reset default, read/write MMIO
and video dirty flag. t32-runx renders the two planes using a 16-color
VGA-style palette. t32-run retains plain-text display and can inspect
attribute bytes with 'e 0x900080f0 5'.

The Blackjack C TTY adapter writes the current attribute on
printable output and erasure. Shared parser recognizes ESC[32m
(normal green), ESC[92m (bright green), ESC[0m reset.
TTY state moved from 0x2300 to 0x6900 because 0x2300 was being
overwritten by other guest data.

## Verified
make vm builds the emulator and GUI.
make -C vm/libt32vm test: 23/23 PASS including attribute MMIO.
Blackjack 'make test-color': both VM1 and VM2 raw .img
boot and print GREEN; attributes at row 4 are 02 02 02 02 02.
These tests use O:/t32/vm/t32-run/bin/t32-run.exe rather than
an older installed emulator.

## Remaining
Production VHD replacement is blocked while blackjack.vhd is held
open: build-images.py fails os.replace with WinError 5.
Stop the running VM(s), then run 'make image' to replace the VHDs
and complete production VHD tests. Do not force overwrite a live disk.

Attribute scrolling currently follows the character console only
for individual writes, not the legacy putchar scroll-copy path.
Add coordinated attribute scrolling and expand CSI SGR beyond
two parameters in a follow-up sprint.

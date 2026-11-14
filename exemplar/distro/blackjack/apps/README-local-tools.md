# Local utility ports: getpid and lsblk

Source references: `O:\local\oddball\getpid.c` and `O:\local\util-linux\lsblk.c`.

Build: `python build-local-tools.py` from this distro directory.
Images: `build/getpid.bin`, `build/lsblk.bin`, linked at the Blackjack
process loader address `0x00068000`.

Installation: `/usr/local/bin/getpid`, `/usr/local/bin/lsblk`.
Both are included in `disk-common.script`.

## Kernel API

SVC 28 = `getpid()`: return the caller's PID from the current process
slot's PCB (PCB base `0x2400 + slot * 160`). This is distinct from the
PCB slot index and works with multiple processes.

## lsblk scope

The original Linux utility depends on `/sys/class/block` and
`/proc/mounts`. Neither interface exists in Blackjack yet.
The T32 port reads the T3D1 controller's sector count for slots 0..3
using MMIO `0x9000101C` (select device) and `0x90001018` (sectors),
then restores device selection to zero. Sizes are integer MiB.

**Limitation:** the `tda1` root partition line is specific to the
current Blackjack GPT/EXT2 image, not general GPT partition discovery.
Partition size is shown as `-` rather than invented. Future work:
kernel block-device enumeration API, GPT parsing, mount table and
read-only/removable flags. User applications should eventually use
kernel interfaces instead of direct MMIO.

Regression: `python tests/test_local_tools.py` with
`build/blackjack.vhd` fixed-format compatibility image.

Both tests passed in `t32-run` on 2026-11-08.

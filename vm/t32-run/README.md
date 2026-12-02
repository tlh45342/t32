# t32-run 0.0.6

`t32-run` is the reference runtime and command-line monitor for the T32 virtual CPU.
The reusable VM core is now owned by the sibling `vm/libt32vm` project.

## Build

```text
make
```

Build products:

```text
bin/t32-run.exe     Windows
bin/t32-run         Linux/macOS
```

`make` automatically asks the sibling `../libt32vm` project to build its
canonical `lib/libt32vm.a` first.

## Run a flat binary directly

```text
t32-run program.bin 0x1000
```

The second argument is the load address and initial program counter.

## Interactive/script mode

Run without arguments:

```text
t32-run
```

A script may also be redirected into the monitor:

```text
t32-run < test.script
```

## Install

The default Windows destination is `%USERPROFILE%/.local`; the default
Linux/macOS destination is `$HOME/.local`.

```text
make install
```

Override the prefix when needed:

```text
make install PREFIX="C:/Program Files/libvm"
```

Installed files include:

```text
bin/t32-run[.exe]
lib/libt32vm.a
include/t32.h
include/t32_opcodes.h
```

The VM library and public VM headers are installed by the sibling `libt32vm`
project; `t32-run` is now a consumer of that library rather than its owner.

## Version

The public version is defined once in:

```text
include/version.h
```

Current version: **0.0.6**

## Text display

T32 provides an 80x25 memory-backed text display:

```text
base address : 0x90000000
cell format  : one ASCII byte
size         : 2000 bytes
```

Guest programs write characters directly to this video-memory range. In the
monitor, render the display with:

```text
display
display raw
```

`display` trims unused rows and trailing spaces. `display raw` renders the full
80x25 display.


## Virtual disk (0.0.6)

`t32-run` includes a first synchronous, sector-oriented virtual disk device.
The backend is a regular host file whose size must be a multiple of 512 bytes.

Monitor commands:

```text
disk create disk.img 2048
disk attach disk.img
disk info
disk detach
```

Guest-visible MMIO begins at `0x90001000`:

```text
+0x00  ID            read-only, 0x54334431 ("T3D1")
+0x04  STATUS        ATTACHED/READY/ERROR bits
+0x08  COMMAND       write 1=READ, 2=WRITE
+0x0c  LBA           sector number
+0x10  ERROR         0=none, 1=no media, 2=range, 3=I/O, 4=bad command
+0x14  SECTOR_SIZE   read-only, 512
+0x18  SECTOR_COUNT  read-only
+0x100 DATA          512-byte sector buffer
```

The first device model is deliberately PIO-like and synchronous. A READ command
loads one sector into the MMIO data buffer; a WRITE command commits the buffer
to the selected LBA. This keeps the guest contract simple while allowing the
host-file backend to be reused later by `t32-node` and, eventually, VDISK.


## Runtime scope and platform direction

`t32-run` is intentionally a **single-vCPU** reference runtime. Multi-vCPU/SMP
execution is deferred to a later VM/node architecture.

The next local interactive runner is planned as `t32-runx`. Its initial scope is
deliberately narrow:

```text
platform      Windows only
vCPU          1
display       existing 80x25 T32 text display
disk 0        ./disk.img when present
disk 1        ./disk2.img when present (planned convenience)
keyboard      minimal text/ASCII input, planned shortly after first display proof
mouse         out of scope
network       out of scope for the first shim
```

`t32-runx` is a developer/reference host, not the portable or enterprise console
architecture. Windows-specific presentation code must remain above `libt32vm`;
guest-visible CPU and device contracts should remain host-independent.

The long-term service path is:

```text
T32 guest
    |
guest-visible display / keyboard / disk / NIC contracts
    |
libt32vm
    |
t32-node
    |
VCONSOLE / VDISK / SWITCHYARD
    |
Foundry
```

A local `t32-runx` implementation therefore proves the contracts without becoming
a second Foundry implementation.

## VM service-loop direction

The current 0.0.6 disk command is synchronous. A near-term runtime refactor is
expected to introduce a general device-service seam: execute guest instructions,
service virtual devices, pump host events, refresh presentation, and repeat.

Device service must remain conceptually separate from CPU idle/HALT so that
virtual hardware can continue to make progress while a guest CPU waits.

## Near-term platform devices

Planned early platform facilities are a minimal keyboard MMIO device, timer,
RTC, guest-requested shutdown/reset, interrupt delivery, and asynchronous disk
service after the synchronous contract is established. Mouse/GUI guest semantics
are intentionally deferred.

## Storage architecture boundaries

The virtual disk device implemented in 0.0.6 is only the **raw block-device
layer**. A host `disk.img` is currently just a sequence of 512-byte sectors.

The storage design is separated into four contracts: block device, disk layout,
filesystem, and boot convention.

A future `t32-disk` utility is expected to become the reference CLI for creating,
inspecting, partitioning and eventually formatting T32 disk images. Guppy may
provide a graphical view of the same documented formats.

A small T32-native filesystem/layout is a possible bootstrap target. EXT2 is an
important early interoperability target, especially for a future read-only
firmware boot path. FAT-family and NTFS knowledge remain useful future work but
are not required for the first T32 BIOS.

## Firmware and boot policy

Early firmware may simply attempt `disk0`. The architecture should not hard-wire
firmware permanently to that one source, because later boot sources may include
disk0, disk1, and network boot.

Persistent firmware preferences such as boot order may eventually justify a
small T32 NVRAM/firmware-settings facility. VM topology itself—RAM size, vCPU
count, and attached devices—should remain authoritative in the VM/host layer
rather than being duplicated into a PC-style CMOS structure.

No virtual CMOS/NVRAM implementation is required for the initial `t32-runx`
milestone.


## Current interactive-device contracts

The T32 platform now also includes:

```text
0x90002000  keyboard MMIO
            polling ASCII FIFO; STATUS + DATA

0x90004000  platform-control MMIO
            guest POWER_OFF and RESET requests
```

Host policy is intentionally outside `libt32vm`: the library records lifecycle
requests, while hosts such as `t32-runx` decide what those requests mean to the
application.

## Relationship to t32-runx

`t32-run` remains the command-line/headless reference host. The sibling
`t32-runx` application is a Windows-only interactive host using the exact same
`libt32vm` CPU and device implementation.

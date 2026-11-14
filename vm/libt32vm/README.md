# libt32vm

`libt32vm` is the canonical host-native T32 virtual-machine core.

It is deliberately independent of any particular host application. The same
library is consumed by:

```text
t32-run     command-line monitor / headless reference host
t32-runx    Windows interactive developer host
t32-node    planned service/node host
```

The library currently owns:

- one T32 vCPU model
- guest RAM and register state
- instruction execution
- 80x25 text-display MMIO
- synchronous virtual-disk MMIO
- polling keyboard MMIO/FIFO
- platform-control MMIO for guest POWER_OFF / RESET requests

`t32-run` and `t32-runx` provide host policy and presentation; they do not own
separate CPU/device implementations.

## Build and test

```text
make
make test
```

## Install

```text
make install
```

Installs:

```text
lib/libt32vm.a
include/t32.h
include/t32_opcodes.h
```

## Current scope

`libt32vm` is currently single-vCPU. SMP/multi-vCPU, timer, RTC, IRQ delivery,
asynchronous disk service, and virtual networking are later platform work.


## RTC MMIO v0.1

The VM exposes a minimal read-only real-time clock at `0x90003000`:

```text
+0x00  ID      0x54335231 ("T3R1")
+0x04  STATUS  bit 0 = VALID
+0x08  EPOCH   UTC Unix seconds (32-bit)
```

The RTC deliberately exposes time, not formatting. Guest software can convert
the epoch value into calendar fields. Writes are rejected. A separate monotonic
timer/performance counter belongs to the next device contract.

## Experimental Switchyard NIC (Phase 2)

The first T32 network device is a polling raw-Ethernet MMIO NIC.  The host side
uses installed `libsy.a`; the guest sees only the NIC.  There is intentionally
no ARP/IP/UDP implementation in libt32vm.

MMIO base: `0x90005000` (`T3N1`).  TX and RX each have a 1518-byte frame buffer.
The initial contract supports SEND, RX_READY, and RX_ACK; interrupts are deferred.

For the development probe, install `vm/tools/libsy` first, start Switchyard, then
run a libsy listener and the libt32vm network test.  The test VM uses the temporary
MAC `02:53:59:00:02:01` and sends EtherType `0x88B5` with payload
`HELLO FROM T32 NIC` to `02:53:59:00:01:01`.

Windows example:

    cd vm\tools\libsy
    make clean
    make
    make install

    rem shell 1
    sy-test listen 192.168.150.111

    rem shell 2
    cd vm\libt32vm
    make clean
    make
    make test
    make test-network SY_HOST=192.168.150.111

`t32-run --net 192.168.150.111` also attaches the same temporary development NIC.
The hard-coded MAC is scaffolding only; persistent per-VM MAC configuration belongs
in VM Manager in a later phase.

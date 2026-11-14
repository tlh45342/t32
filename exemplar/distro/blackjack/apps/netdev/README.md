# Blackjack/T32 network hardware inventory

`netdev` reports detected T3N1 NIC hardware. It currently probes
the one documented T3N1 MMIO base, `0x90005000`, checks the ID
`0x54334e31`, and reads status and MAC registers. This is hardware
discovery, not network configuration.

Only eth0 is supported by the current emulator hardware mapping.
Do not probe arbitrary MMIO ranges for nonexistent adapters. Add
additional documented MMIO slots to the inventory when VM hardware
supports multiple NICs.

Build all network commands with `python build-network-tools.py`.
The distro disk builder installs `netdev` at `/usr/local/bin/netdev`,
`ifup` and `ifdown` at `/sbin`.

The original `O:\local\ifupdown` source targets Blackjack/x86 and
uses 16-bit inline assembly and int 0x60. The existing T32 ports in
`apps/ifup` and `apps/ifdown` use Blackjack/T32 ioctl syscalls;
the original local sources were left untouched.

A test image without attached Switchyard network reported link down
and MAC 00:00:00:00:00:00. This does not validate MAC discovery
on an attached network, nor actual IP changes. Future regression:
attach network, compare netdev MAC and link with VM configuration;
test ifup/ifdown state transitions and multiple NICs.

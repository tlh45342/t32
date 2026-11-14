# Blackjack/T32 initial software loopback support — build 0004

The kernel ping syscall now routes the 127.0.0.0/8 block and the
guest's own configured eth0 IPv4 address locally, before inspecting
T3N1 link state or performing ARP. `ip a` reports `lo` at
127.0.0.1/8. `netdev` reports the software loopback and probes the
documented T3N1 hardware slot.

This is an INITIAL ICMP/local-address loopback implementation:
the ping syscall completes local echo requests directly. It is not
yet a general software IP receive/transmit queue. Future UDP and TCP
loopback sockets will require a real packet delivery path and socket
demultiplexing. Do not treat local ping PASS as proof that UDP NTP
works on 127.0.0.1.

To build:
    python dev/build-kernel.py
    python build-network-tools.py

Also rebuild `apps/ip/main.c` and link it with the runtime library.
Install `build/blackjack.bin` as `/boot/kernel`,
`build/ip.bin` as `/usr/sbin/ip`, and `build/netdev.bin`
as `/usr/local/bin/netdev`.

Test with a fixed VHD in `build/loopback-test.vhd`:
    python tests/test_loopback.py

The candidate dynamic VHD is
`build/blackjack-loopback-candidate.vhd`.
The production `blackjack.vhd` is NOT overwritten while the VM
might be running. Shut down the VM before swapping disk images.

The original ARP timeout to 10.0.0.1 occurred because it was
the guest's own assigned eth0 address, and local-address delivery
was missing. For remote destinations ARP still requires an attached
working Ethernet/Switchyard connection.

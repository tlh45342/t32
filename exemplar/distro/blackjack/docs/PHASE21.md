# Blackjack/T32 0.0.34 - filesystem network configuration

Phase 21 moves IPv4 configuration out of MAC-derived kernel policy and into
machine-specific `/etc/network/interfaces` files.

- VM1 and VM2 are independently created by Guppy; no VM image copying.
- The normal build produces only `blackjack.img` and `vm2.img`; VM3 is removed.
- VM1 gets `10.0.0.1/24`, VM2 gets `10.0.0.2/24`; both use gateway `10.0.0.254`.
- `/usr/sbin/ifup` parses the static `eth0` stanza at shell startup.
- SVC 26 ioctl adds setters for address, netmask, interface flags and route.
- `ip a` and `route` read back kernel state, not the configuration file.
- Phase 20B shell arena and T3N1 32-bit MAC MMIO fixes are retained.

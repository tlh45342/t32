# TCP Sprint 1 — BLACKJACK/T32

Implemented `kernel/tcp.c` and linked it through `dev/build-kernel.py` into the guest kernel. `blackjack_net_poll()` dispatches IPv4 protocol 6 to `tcp_receive_ipv4()`.

Current receive path checks Ethernet type, IPv4 version, IPv4 header length, IP total length against the received frame, TCP header length, and TCP pseudoheader checksum. It returns a SYN classification but does not yet process connections or send a SYN-ACK.

`tcp_send_syn(dst, dport, sport, seq)` builds a 20-byte IPv4 header and 20-byte TCP SYN with pseudoheader checksum, uses the existing ARP cache/routing, and transmits through MMIO. On ARP cache miss it initiates resolution and returns -11; the caller must retry after resolution. It is not yet exposed as a syscall or called by userland.

**Not implemented:** listening, connection table, SYN-ACK/ACK handshake, retransmission, TCP data transfer, FIN/RST handling, TCP userland libc wrappers. The two downstream TCP diagnostic programs remain object-only until those are available.

**Next validation:** add a controlled raw TCP segment injection test, verifying checksum rejection and SYN classification; independently inspect a transmitted SYN with a host-side packet parser. Boot and existing UDP regressions only establish absence of obvious regressions, not TCP correctness.

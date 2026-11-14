# Blackjack/T32 0.0.35 - kernel ARP/ICMP networking

Phase 22 moves the first real wire protocols out of `icmpd` and into the
Blackjack kernel.  `icmpd` is no longer built or installed in production
images.

Highlights:
- kernel Ethernet RX service while the console is idle
- kernel ARP request/reply and 8-entry neighbor cache
- kernel IPv4 + ICMP echo request/reply
- SVC 27 used by `/bin/ping`; ping no longer touches T3N1 MMIO
- `/sbin/ifup` and `/sbin/ifdown`; `ifup -a --read-environment` is accepted
- `netprobe` reports Unix interface `eth0` and hardware device `T3N1`
- route display enumerates the directly-connected route and configured default
- `/etc/network/interfaces` remains the source of VM-specific IPv4 policy
- VM1 and VM2 images remain independently built; no VM3 image is produced

Sandbox two-VM acceptance test (real Switchyard daemon + two libt32vm machines):
- VM1: 10.0.0.1, MAC 02:53:59:00:02:01
- VM2: 10.0.0.2, MAC 02:53:59:00:02:02
- VM2 `ping 10.0.0.1` receives an ICMP echo reply
- VM2 ARP learns 10.0.0.1 -> 02:53:59:00:02:01
- VM1 ARP learns 10.0.0.2 -> 02:53:59:00:02:02

T3N1 maps to `eth0`.  A second interface (`eth1`/T3N2) is intentionally not
implemented in this phase; the userspace naming boundary now keeps the Unix
interface name distinct from the virtual hardware device name.

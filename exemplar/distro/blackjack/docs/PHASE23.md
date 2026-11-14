# Blackjack/T32 Phase 23 - route -> neighbor -> ARP -> ICMP

Phase 23 makes the Phase 22 network path explicit and removes the remaining
/24 routing shortcut.

* eth0's own MAC is kernel-visible from T3N1 and is reported through ioctl.
* The local IP/netmask/default gateway remain configured by ifup.
* The neighbor table starts empty; the local machine is not its own neighbor.
* ping asks the kernel to send ICMP.  It does not know or construct Ethernet/ARP.
* The kernel performs route selection first.
* A directly connected destination is its own next hop.
* A non-local destination uses the configured gateway as its next hop.
* Neighbor misses generate ARP requests.
* Incoming ARP requests and replies teach the neighbor cache from the sender.
* ARP requests for the local IP are answered by the kernel.
* After resolution, ICMP is sent to the learned next-hop MAC.
* Subnet selection honors the configured netmask rather than assuming /24.

Expected two-VM proof:

    vm1: arp                  # initially empty
    vm2: arp                  # initially empty
    vm2: ping 10.0.0.1       # ARP + ICMP
    vm2: arp                  # contains 10.0.0.1 -> ...:01
    vm1: arp                  # contains 10.0.0.2 -> ...:02

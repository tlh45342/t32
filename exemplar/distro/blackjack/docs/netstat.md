# BLACKJACK network counters

`netstat -i` reads twelve persistent kernel counters through syscall 36.
The counters are stored in kernel-reserved guest RAM at `0x00033000` and
reset on boot. They count calls to the kernel's T3N1 send and receive paths,
ARP handling, UDP delivery, and ICMP handling.

The counters are diagnostic and are not yet full NIC hardware statistics:
`netprobe` writes directly to the T3N1 MMIO registers, bypassing the kernel
send function, so its transmitted test frame is **not** included in the
kernel TX count. Likewise, the receive count reflects frames consumed by
`blackjack_net_poll()`, not frames waiting unread in the device.

## Two-VM diagnosis

On VM1 (DNS server), run `named &`, then `netstat -i`.
On VM2 (DNS client), run `netstat -i`, then `nslookup www.cnn.com`, then
`netstat -i`. Run `netstat -i` again on VM1.

Interpret changes:

- VM2 ARP misses/ARP TX, but VM1 ARP RX unchanged: virtual switch delivery,
  ARP request, or receive polling needs investigation.
- VM1 ARP RX increments but VM2 UDP TX does not: inspect ARP reply and cache.
- VM2 UDP TX increments, but VM1 UDP RX does not: inspect IPv4 receive polling,
  Ethernet delivery, and UDP parsing.
- VM1 UDP delivered increments, but VM1 UDP TX does not: inspect `named` reply.
- VM1 UDP TX increments, but VM2 UDP RX does not: inspect return path.

`netstat -i` is intentionally small; it is not a packet capture tool.
Regression: `python tests/test_netstat_guest.py` boots `t32-run` and confirms
that UDP counters persist and increase across separate processes.

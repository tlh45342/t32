# DNS simulator — phase 1

The authoritative DNS A-record wire engine, UDP server, and nslookup client run on the **host** with Python. They do not yet run as Blackjack guest binaries. Blackjack currently has ARP/IPv4/ICMP but lacks the guest UDP socket API required to run these programs inside the VM.

## Files
- `dns_wire.py`: DNS wire encoding/decoding and authoritative A-record responses
- `dns_server.py`: host UDP listener (default `127.0.0.1:1053`)
- `nslookup.py`: host UDP DNS client
- `zones/*.zone`: one BIND-like zone file per domain, with `$ORIGIN` and `IN A` only
- `resolv.conf`: guest resolver configuration, installed at `/etc/resolv.conf`

## Run on host

    cd network/dns
    python test_dns.py
    python dns_server.py --bind 127.0.0.1 --port 1053

In another terminal:

    python nslookup.py www.example.local --server 127.0.0.1 --port 1053

The default resolver configuration points to `10.0.0.1`, which is **not** the default host simulation listener. To test the host simulator, explicitly override the server as shown. Binding port 53 to the VM1 address will become relevant once UDP transport is implemented.

## Behavior and limitations
- No recursion or forwarding; names outside configured zones are REFUSED.
- Missing names inside a configured zone return NXDOMAIN.
- A queries are answered; other types return NOERROR with zero answers.
- Example addresses for google.com and cnn.com are synthetic test data, not verified current public DNS addresses.
- This is an intentionally small simulator, not a complete BIND implementation. No SOA, NS, AAAA, CNAME, EDNS, TCP fallback, dynamic updates, or DNSSEC.
- Packet processing should later add stricter length and compression-pointer bounds and rate limiting before any public network exposure.
- `dev/disk-common.script` installs `/etc/resolv.conf` and `/etc/named/zones/*.zone` into guest disk images; it does not install a working guest DNS server or nslookup executable.

## Next phase
1. Add UDP demultiplexing and socket/bind/sendto/recvfrom syscalls to Blackjack, with regression tests for localhost and VM1↔VM2.
2. Port the DNS wire engine and resolver client to the guest ABI (or a portable C implementation), build `dns-server` and `nslookup` binaries.
3. Run VM1 authoritative server at `10.0.0.1:53`, VM2 client with `nameserver 10.0.0.1`, verify A response over virtual Ethernet.

Canonical daemon source is maintained in O:\local\named; this directory retains the T32 integration snapshot.

# libsy 0.0.1

Small host-side C client for Switchyard protocol v1. It transports opaque Ethernet frames; it does not implement ARP, IP, UDP, NTP, or any T32-specific behavior.

Build with `make`. This produces `libsy.a` and `sy-test` (`sy-test.exe` on Windows).

For a live test, run `switchyardd.py` somewhere, then point the test at it. On Windows cmd.exe:

    set SY_HOST=192.168.150.111
    make test

The default host is 127.0.0.1. The live test creates two temporary endpoints with MACs `02:53:59:00:01:01` and `02:53:59:00:01:02`, sends EtherType `0x88B5` with `HELLO FROM LIBSY`, and expects the receiver to see it.

Manual test in two shells:

    sy-test listen 192.168.150.111
    sy-test send 192.168.150.111

`make install` installs `sy.h` and `libsy.a` under `%USERPROFILE%/.local` on Windows by default.

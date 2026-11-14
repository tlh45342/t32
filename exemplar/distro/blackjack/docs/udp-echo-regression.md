# UDP echo and cross-VM DNS regression

The one-shot native C utilities live in `O:/local/named/src/test-receive.c` and `test-send.c` and install to `/usr/local/bin/`. They use shared BLACKJACK CRT0 and UDP syscalls, with no application-specific startup assembly.

VM1: `test-receive &` binds port 40555, prints the received 13-byte payload and echoes it to the source IP/port.
VM2: `test-send` binds port 40556, sends `T32-UDP-PING!` to 10.0.0.1:40555, verifies exactly 13 returned bytes, and prints PASS.

Run `python tests/test_udp_echo_two_vm.py` after `make image`; the harness launches two independent `t32-run` guests with distinct MAC addresses on Switchyard and asserts the sender PASS. `python tests/test_dns_two_vm.py` asserts that the server listens on UDP 53 and VM2 resolves www.cnn.com to 151.101.3.5. Both are registered under Makefile regression targets.

## Root causes corrected (2026-11-13)

1. Console input waited indefinitely inside the kernel's keyboard polling loop. That loop serviced NIC RX but never returned to the shell; the shell could not yield to background tasks. The console read now returns -11 (EAGAIN) when no key is ready, and the shell yields on that result. The test confirmed a background receiver resumes after its first yield.
2. A foreground UDP client waiting for a reply did not poll the NIC. The UDP receive syscall now polls the network before reporting an empty mailbox. The two-VM echo test now verifies the full reply payload, not just a kernel delivery counter.

Validated: `make image` passed boot/console/CRT0/stack checks, `test_udp_echo_two_vm.py` passed, `test_dns_two_vm.py` passed, and `test_dns_udp_guest.py` passed.

Logs: `build/udp-poll-test.log`, `build/dns-final-regression.log`, `build/dns-local-regression.log`.

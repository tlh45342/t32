# TCP first-sprint diagnostic applications

`src/test-tcp-send.c` and `src/test-tcp-receive.c` are guest C sources, mirrored under `O:/local/tcp/src`. Both compile as T32 object files with `t32-cc -c` and use the existing shared CRT0 (no application-specific start.s).

These are **not yet runnable**: the guest kernel and libc do not implement `blackjack_tcp_connect`, `blackjack_tcp_listen`, `blackjack_tcp_accept`, `blackjack_tcp_send`, `blackjack_tcp_recv`, or `blackjack_tcp_close`. They intentionally remain outside `make image` until those interfaces are implemented and linked. Existing `test-send`/`test-receive` in `downstream/named` use UDP, not TCP.

## First working milestone

1. Implement TCP segment parsing, IPv4 protocol 6 dispatch, pseudoheader checksum, and transmission through existing ARP/routing.
2. Implement a bounded per-connection state machine: CLOSED, LISTEN, SYN-SENT, SYN-RECEIVED, ESTABLISHED, FIN-WAIT, CLOSE-WAIT. Validate sequence/acknowledgment numbers; handle retransmission and timeout.
3. Expose six transport calls through the kernel syscall dispatcher and libc wrappers. Avoid new CRT0 or application-specific assembly.
4. Link/install both guest applications in the two images. VM1 runs `test-tcp-receive`, VM2 runs `test-tcp-send` against 10.0.0.1:40557. Verify the exact eight-byte `TCP-PING` echo, then close.
5. Add a two-VM regression and failure tests for timeout, bad checksum, duplicate SYN, and retransmission.

Object-only compilation is a preparation step, **not** proof of TCP networking.

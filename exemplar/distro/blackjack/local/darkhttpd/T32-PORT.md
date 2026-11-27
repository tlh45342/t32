# darkhttpd / BLACKJACK T32 feasibility

Upstream source: `O:/local/darkhttpd/darkhttpd-master` (including COPYING and upstream Makefile). This directory is an unchanged downstream copy for porting experiments; do not edit upstream without separately syncing reviewed changes.

Probe: `t32-cc -c downstream/darkhttpd/darkhttpd.c -o build/darkhttpd.o` and `t32-cc --blackjack downstream/darkhttpd/darkhttpd.c -o build/darkhttpd.bin` both fail at line 20 (`static const char` initialized declarations). Logs: `build/darkhttpd-compile.log`, `build/darkhttpd-blackjack-probe.log`. No executable was built or installed.

Major API dependencies found by inspection: BSD IPv4/IPv6 stream sockets (`socket`, `bind`, `listen`, `accept`, `recv`, `send`, `setsockopt`), nonblocking descriptor handling, `select` and fd sets, `sendfile` or read/write fallback, POSIX filesystem metadata and directory traversal, `fork`, signal handling, privilege changes, time formatting, and a substantial C standard library. TCP in the kernel and a descriptor-based socket layer are prerequisites for an actual server. Compile failures alone are not proof these APIs are unavailable; audit libc headers and symbols individually.

Suggested progression: (1) isolate the line-20 parser limitation with a tiny compiler regression; (2) inventory libc/header gaps; (3) get a minimal TCP echo server running; (4) port a reduced darkhttpd build with IPv6 and optional platform features disabled; (5) integrate HTTP GET and static file regression tests. Preserve the original license.

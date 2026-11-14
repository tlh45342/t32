# BLACKJACK/T32 named service identity and ps aux

## Account and service definition

Guest passwd/group now contain named, UID/GID 53. The image contains
/etc/myinit/services/named.service with User=named, ExecStart=/usr/sbin/named,
Type=simple, Restart=no. The account's home is /var/empty and its shell is
/sbin/nologin (not yet installed; interactive login is not implemented).

## Process identity ABI

Kernel metadata stores one effective UID per process slot at 0x5C00, with
UID 0 for initial shell and inheritance on spawn. New syscalls:

- SVC 31: getuid() -> effective UID
- SVC 32: set_child_uid(pid, uid), root-only and only for direct children;
  supported target UIDs are 0 and 53
- SVC 23: ps(mode), mode 0 is old ps; mode 1 is user-oriented output

Shared runtime wrappers live in runtime/libt32/src/io/blackjack_extra.s.
The shell accepts ps aux and ps -aux and prints USER PID PPID STAT COMMAND.
This is a small subset of the conventional Unix ps aux columns; it does not
invent %CPU, %MEM, RSS, VSZ or other unmeasured values.

Until myinit's guest event loop and IPC are operational, the shell has an
interim test command: service named start. It spawns /usr/sbin/named,
assigns UID 53 before yielding, and returns to the shell. It does not
implement a real systemctl or full daemon supervision.

## Security and lifecycle limitations

UID tracking is currently identity metadata, not full Unix privilege
enforcement. Filesystem permissions, process memory isolation, and
network capability checks are not implemented. Do not treat User=named
as a security boundary yet. UID changes are not atomic with spawn and
must occur before scheduling the child. For the final manager, use an
atomic spawn-as-UID operation or a stopped-child handshake.

The named C program is still a zone-file utility, not a persistent UDP
server. A long-lived DNS daemon and real service lifecycle remain future
work. The named process may exit before ps aux observes it.

## Test

From O:/local/myinit: make test
From BLACKJACK test VHD: python tests/test_named_uid_ps.py

The test uses build/blackjack-named-uid-test.vhd so that an active t32-runx
session can keep the ordinary blackjack.vhd open. The test exercises
ps aux and service named start, and verifies the named USER field.

When no VM holds the production VHD, make image can publish the updated
blackjack.vhd. Until then, a completed test VHD is available separately.

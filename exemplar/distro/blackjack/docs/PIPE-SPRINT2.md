# Blackjack/T32 pipe engineering — Sprint 2 (2026-11-09)

## Implemented

- SVC 30: `dup2(oldfd,newfd)` using r1/r2, returning newfd or -9 (EBADF).
- Unified `blackjack_fd_close_slot` for descriptor kinds, including standard descriptors 0/1/2. Pipe endpoint refcounts are decremented on close.
- `dup2` validates source before touching destination; self-duplication succeeds for a valid source; replacement closes destination first. Pipe readers/writers gain a reference on duplication.
- Regular-file writes now permit redirected descriptors 0/1/2 based on descriptor kind, rather than hardcoding fd >= 3.
- No global open-file-description table yet: regular-file offsets are copied, not shared. This is not full POSIX dup2 semantics for files.

## Verified

- `make kernel` PASS.
- `tests/test_pipe_sprint1.py` PASS, `tests/test_pipe_inherit.py` PASS (prior to final minor regular-file fd check change).
- `tests/test_pipe_dup2.py` PASS on disposable `build/dup2-test.img` after final kernel rebuild. Guest prints `PIPE DUP2 PASS`, exit status 0. Test covers stdout-to-pipe replacement, writing via fd 1, reader contents, last-writer EOF, invalid oldfd, self-duplication, and restoring stdout via stderr.
- Production VHDs were not overwritten. Existing unrelated working tree changes were preserved.

## Next

1. Introduce global open-file descriptions for shared regular-file offsets and lifetime tracking.
2. Add targeted replacement tests for two endpoints of the same pipe, descriptor exhaustion, and close-after-inheritance.
3. Add blocking pipe waits and scheduler wakeups, then shell pipeline parsing.

## Reproduce

```
make kernel
python dev/build-dup2-test.py
python tests/test_pipe_dup2.py
```

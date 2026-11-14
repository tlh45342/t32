# Sprint 3 — Global open-file descriptions (incremental)

## Implemented and guest-tested (2026-11-10)

- Added a fixed pool of 64 global descriptors (GFDs), 16 bytes each, at `0xE5000`. Each entry has reference count, inode, shared offset, and kind. A zero reference count marks a free slot.
- Existing process FD kind table at `0x2200` remains intact for the assembly SVC dispatch ABI. Regular-file and directory descriptor entries store a GFD handle (index + 1) in the per-process `0x5B00` slot; `fd_offset_address()` resolves the handle to the shared offset word in the GFD.
- `fd_allocate()` allocates the GFD and returns `-24` when the process FD table is full, `-23` when the global table is full. It does not allocate a GFD until a process FD slot is available.
- `dup2()` acquires the source GFD reference before releasing its destination, so replacement is safe even when both descriptors already share one GFD. Spawn inheritance acquires each inherited regular-file/directory GFD. Close releases it.
- `blackjack_fd_release_all()` separates cleanup from TTY initialization. Exit, kill, and reap release only; process initialization reinstalls TTY 0/1/2.
- Extended guest `apps/dup2test` regression: two independent opens of `/etc/motd` have independent offsets; `dup2()` of one open shares its offset. The existing pipe redirection/EOF checks remain.

## Verification

```
make kernel
python dev/build-dup2-test.py
python tests/test_pipe_dup2.py
python dev/build-pipe-test.py
python tests/test_pipe_sprint1.py
python dev/build-pipe-inherit-test.py
python tests/test_pipe_inherit.py
```

## Still outstanding

- Pipe endpoints now use GFD handles. Each pipe creates distinct read/write GFDs; `dup2()` and inheritance acquire references, and the last release of an endpoint GFD decrements the pipe's live-endpoint count. A pipe is freed after both endpoint counts reach zero. Existing SVC kind dispatch remains unchanged.
- TTY descriptors now also use GFDs: `blackjack_fd_tty_install` installs separate standard-stream descriptions; `blackjack_sys_open_tty` allocates `/dev/tty` and `/dev/console` descriptions; the assembly open handler delegates TTY allocation to C. Close, `dup2`, inheritance, and exit use the same GFD reference operations as files and pipes.
- Guest `dup2test` checks five TTY opens, process-FD exhaustion (`-24`), TTY alias replacement, closing one alias, zero-byte TTY write, `/dev/console` reopen, and reuse after close. Kernel build and all three guest suites passed.
- Guest `dup2test` now verifies same-GFD `dup2` replacement, closing one alias while the other remains valid, and twelve consecutive pipe create/duplicate/read/close/EOF cycles.
- Fixed spawn-time GFD leak: `blackjack_sys_spawn` no longer calls `blackjack_fd_reset` before inheriting the parent FD table. Reset had allocated three temporary TTY GFDs and then overwritten the child FD slots, leaking all three. Spawn now releases any stale child descriptors and inherits directly.
- Expanded `apps/pipeparent/main.c` to exercise 12 consecutive pipe/spawn/wait/reap/EOF cycles. Rebuilt kernel and reran `test_pipe_inherit.py`, `test_pipe_dup2.py`, and `test_pipe_sprint1.py`: all PASS (2026-11-10).
- Still add explicit global table exhaustion, inherited regular-file offsets across parent/child, process kill/reuse, and directory offset regression cases. Process-FD exhaustion and repeated normal exit/reap are covered.
- Confirm the global table address is reserved in the platform memory map and enforce initialization of the pool at kernel boot.
- No blocking pipe or scheduler wake-up changes are part of this sprint.

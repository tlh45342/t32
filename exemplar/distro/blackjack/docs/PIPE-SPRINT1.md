# Blackjack/T32 pipe engineering — sprint 1 and inheritance (2026-11-09)

## Verified

* SVC 29: `pipe(int *pair)`, writes two FD numbers to guest memory.
* Four kernel pipe objects, 1024 bytes per object; descriptor kind 4 read, kind 5 write.
* `read` and `write` dispatch through pipe objects. Empty with writer returns -11 (EAGAIN); full returns -11; last writer closed and empty returns 0 (EOF); no readers returns -32 (EPIPE). These are NONBLOCKING semantics, not a completed POSIX blocking pipe.
* `close` decrements the appropriate endpoint reference count. Last endpoint frees pipe object.
* `spawn` copies all eight parent FD slots into child and increments inherited pipe endpoint counts. Regular-file offsets are copied, not yet shared via global open-file descriptions.
* Process exit, kill, reap and descriptor-table reset release pipe references. Child creation resets old slots before inheriting.
* `tests/test_pipe_sprint1.py` PASS on disposable `build/pipe-test.img` (roundtrip, EAGAIN, EOF).
* `tests/test_pipe_inherit.py` PASS on disposable `build/pipe-inherit-test.img` (child inherits writer, sends four bytes, parent waits, reads data, sees EOF).

## Important constraints

* No `dup2`, blocking read/write or scheduler wakeups yet. The shell does not parse pipelines.
* Eight FDs per process and eight PCB slots; four 1 KiB pipes. Metadata `0xE3000`, ring data `0xE4000`.
* Pipe references are in kernel-owned shared guest RAM. Cache is elsewhere; verify address map before resizing.
* `t32-cc` rejected a standalone forward declaration; the initial test was inadvertently exercising an old compiled kernel. This was corrected by ordering definitions before their callers and requiring a successful kernel rebuild before guest tests.
* Tests operate on disposable `.img` files and never overwrite the production VHDs.

## Next engineering tasks

1. Implement `dup2` and a single close path for all FD types, including 0/1/2; current close still rejects standard descriptors.
2. Implement blocking pipe operations, process wait queues and wakeup on close/read/write; no busy spin.
3. Add buffer-full, wraparound, multiple-pipe, descriptor-exhaustion, broken-pipe and process-kill regression cases.
4. Build tokenizer and pipeline execution in `/bin/sh` only after the FD plumbing is proven.

## Reproduce

From `O:\\t32\\exemplar\\distro\\blackjack`:

```
make kernel
python dev/build-pipe-test.py
python tests/test_pipe_sprint1.py
python dev/build-pipe-inherit-test.py
python tests/test_pipe_inherit.py
```

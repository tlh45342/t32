# BLACKJACK C startup and shared syscall runtime

BLACKJACK applications use the common T32 C compiler with the BLACKJACK process target:

```sh
t32-cc --blackjack apps/hello/main.c -o build/hello.bin
```

The compiler selects `crt0-blackjack.o`, links at 0x00068000 and resolves
syscall wrappers from `libt32.a`. The startup calls `main()`, passes its
return value to `exit()`, and `exit()` invokes SVC 3 via `_exit()`.
At present, `exit()` is a direct termination wrapper; stdio flushing and
`atexit()` handlers are not implemented.

The Stage3 `crt0.o` remains separate: Stage3 applications return to their
loader, whereas BLACKJACK processes terminate through the kernel syscall.
The PID 1 shell is still linked at 0x00070000 by the guest build script.
The kernel's `src/start.s` is a kernel bootstrap, not an application startup,
and is intentionally retained.

Guest syscall, process-control, MMIO, and vi memory wrappers now live in the
shared library under `runtime/libt32/src/io/`. Guest application build
scripts must not assemble `apps/*/start.s`. All 49 old application startup
files and the unused vi startup shim were archived in
`O:/t32/dev/legacy-blackjack-app-startups.zip` and removed from the active
source tree. The kernel `src/start.s` remains in use.

## Stack layout

The kernel assigns the shell slot 1 a 16 KiB stack at 0x7C000..0x7FFFF,
and child slots an 8 KiB downward-growing stack apiece beginning at 0x80000.
The compiler's four-byte local allocation is a function frame, not a process
stack reservation. The kernel installs a sentinel at each child stack bottom;
this is not equivalent to memory protection.

## Regression commands

```sh
cd O:/t32/runtime/crt0 && make test
cd O:/t32/toolchain/t32-cc && make test
cd O:/t32/exemplar/distro/blackjack && make image
python tests/test_stack_guest.py
python tests/test_crt0_guest.py
python tests/test_named_guest.py
```

Regression results after migration: `t32-cc` 1316/1316; Stage3 `crt0`
14/14; `libt32` ABI archive PASS; BLACKJACK `make image` and `make test`
PASS; four `named`/`nslookup` guest tests PASS; nested C stack test PASS.

The DNS sources remain canonical under `O:/local/named/src`.

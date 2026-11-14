# Sprint 2: wc and hexdump (T32)

## Implementation
- `apps/wc/main.c`: supports `-l`, `-w`, `-c`, combined short switches, multiple files, and totals. Uses Blackjack file descriptor API; accepts `-` for standard input.
- `apps/hexdump/main.c`: canonical hex/ASCII output, `-p` plain, `-U` uppercase, `-n` byte limit, `-s` skip, `-w` width 1..64, `-d` decimal offsets. Uses Blackjack file descriptor API; accepts `-` for standard input.
- `wc` ships in `coreutils.deb`; `hexdump` ships in `linux-util.deb`.

## Verification
Build guest binaries with `python dev/build-guest-apps.py`, packages with `python dev/build-coreutils-package.py` and `python dev/build-linux-util-package.py`. Create a disposable image with `guppy do dev/sprint5a-test.script`. Run `python tests/test_wc_hexdump_packages.py` (12/12 PASS on 2026-11-10).

## Limitations
These are T32-specific subsets, not complete GNU utilities. Hexdump width above 16 may wrap on the 80-column console. `-n 0` currently means unlimited, not zero bytes. Word counting is ASCII whitespace based; no Unicode-aware counting. `wc` does not implement `-m`, `-L`, `--files0-from` or long options. Error/exit-status assertions should be extended to inspect guest process exit codes, not just emulator exit status.

## Safety
The tests use `build/sprint5a-test.img`; production VHD images were not modified.

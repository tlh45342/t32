# BLACKJACK/T32 downstream

This tree contains the BLACKJACK/T32 **downstream snapshots** of portable programs maintained under `O:/local` (upstream). It is source code and configuration, not the guest's installed filesystem.

- `named/src`: `named.c`, `nslookup.c`, `test-receive.c`, `test-send.c` copied from `O:/local/named/src`
- `named/config`: local BLACKJACK DNS configuration and zone snapshots
- `spinners/src`: `spin1.c` and `spin2.c` copied from `O:/local/spinners/src`

`make upstream-sync` refreshes downstream snapshots from upstream and the current distro DNS configuration. Review downstream-specific changes before synchronizing, as this operation overwrites the copied source files.

`make image` builds guest executables from **downstream**, not directly from upstream. It installs `named`, `nslookup`, the UDP echo diagnostics, and `spin1`/`spin2` on both images. Programs use shared BLACKJACK CRT0; no application-specific startup assembly.

## Scheduling diagnostic

Boot BLACKJACK and run:

```sh
spin1 &
spin2 &
ps
```

`spin1` renders green on row 2, `spin2` cyan on row 3, both at column 48. Each cycles through `| / - \\` using the cursor-independent `blackjack_console_cell` syscall (37); neither touches the shell cursor. For diagnostic counters use `spin1 --test &` and `spin2 --test &`, which print progress at 8-frame intervals and exit after 32 frames. Both call `blackjack_yield()` 64 times between updates. Run shell commands while the normal spinners animate; in test mode the 8/16/24/32 frame messages demonstrate progress. Stop them using `kill -9 <pid>` with PIDs from `ps`.

The automated regression `make test-scheduler` uses `t32-run`, launches both spinners in the background, submits `ps` commands and checks that each spinner completes 32 frames and that the shell remains responsive. This tests cooperative scheduling, not timer preemption. Its raw emulator output is `build/spinners-guest.log`.

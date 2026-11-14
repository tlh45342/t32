# ntpd for Blackjack/T32 — Stage 1

Source: `O:\local\ntpd\ntpd.c` (original conceptual outline
archived as `ntpd-original.c`). Build from the distro root using
`python build-ntpd.py`. Install to `/usr/local/bin/ntpd`.

## Implemented

- Reads `/etc/ntp.conf` via Blackjack file syscalls.
- Supports `server HOST`, `pool HOST`, and `poll SECONDS` directives
  on newline-terminated lines. Poll range: 16–86400 seconds.
- Defaults: `pool.ntp.org`, 64 seconds.
- `ntpd --check` prints the effective server and poll interval and exits.
- Without `--check`, explicitly reports that transport is not implemented
  and exits nonzero. **It does not synchronize the clock.**

## Limitations and next steps

The current T32 C compiler does not accept the original sketch's typedef
or preprocessing syntax. The guest-compatible implementation uses its
supported subset. `ntpd.h` describes the intended structured API for
later compiler/runtime work; the guest source currently does not include it.

The configuration parser is deliberately minimal: it ignores unsupported
directives, does not yet process multiple peers, and requires newline
termination for a directive. A missing file uses defaults.

Next: implement UDP socket API and NTP packet validation, then guest
clock adjustment. Do not change the host clock. Daemonization comes last.

Tested with a temporary image containing `server time.example.test`
and `poll 128`: `ntpd --check` returned
`ntpd: server=time.example.test poll=128s`.

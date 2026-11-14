# T32 runx console and command performance investigation

## Reproduction
Guest Blackjack/T32: date; ls -la; date perceived slow in t32-runx.
Headless profiling uses the local rebuilt vm/t32-run/bin/t32-run.exe and
build/blackjack.img, avoiding any write to a running production VHD.

## Guest instruction baseline
Test file: exemplar/distro/blackjack/tests/profile_commands.py
Boot: 30M instructions, then keyboard command; run 100k-instruction
slices until a second shell prompt appears. Resolution is 100k.
- echo READY: ~300k
- date: ~300k
- ls: ~1.0M
- ls -la: ~2.8M

The first benchmark measured wall time with fixed 60M instructions for
all commands, so its ~2-3 seconds were NOT command latency. Do not
interpret those times as filesystem measurements.

## Host GUI findings and changes
Before: runx executes at most 20,000 guest instructions per 10ms
WM_TIMER event, a scheduling ceiling of ~2M instructions/second
regardless of host CPU headroom. At this ceiling ls -la needs at least
1.4 seconds of scheduling time.

Before: each WM_PAINT performs 2000 TextOutA calls, one per cell,
including blank cells. Repaint triggered on video dirty flag.

After: 100,000 instructions per timer event (nominal scheduling ceiling
~10M instructions/second) and adjacent equal-attribute characters are
drawn as one TextOutA run per row. Uniform-color screen now ~25
TextOutA calls instead of 2000, without changing ANSI attributes.

Build: make -C vm/t32-runx PASS.
No running VM was stopped; no installed executable was overwritten.

## Verification remaining
Measure real GUI command completion time with newly built runx.exe
after closing the old instance; compare against the original build.
Monitor UI responsiveness under load and validate mixed-color rows.
If latency persists, instrument disk sector reads, exec/load and
guest instruction counts per syscall before changing filesystem caching.

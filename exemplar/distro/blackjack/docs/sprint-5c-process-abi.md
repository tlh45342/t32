# Sprint 5C - Process ABI and cleanup boundary

The C scheduler now uses process accessor functions implemented by kernel/process.c rather than embedded PCB offsets. Accessors cover PID, PPID, state, exit status, saved SP, wait PID/status address, and current slot. The PCB memory layout and T32 assembly ABI are unchanged.

Resource cleanup is separated: process_clear_slot only clears PCB lifecycle fields, while process_reap_slot in main.c first releases descriptors then calls process_clear_slot. Exit continues to release descriptors before marking the zombie, and reaping remains idempotent with respect to released descriptors.

Verification: make kernel PASS. Rebuilt disposable build/sprint5c-test.vhd using Guppy and qemu-img. python tests/test_sprint5c_process.py PASS: EXT2 mounted, shell booted, getpid returned 6 and 9, echo SCHED5B succeeded. Existing VM1/VM2 VHDs untouched.

Remaining: process.h constants are not yet consumed by t32-cc because preprocessing is unsupported. Some process callers in main.c still directly access PCB offsets; the scheduler itself now uses accessor APIs. Per-process kernel stacks and KSP/USP switching are NOT enabled. Add wait/exit stress and pipe regressions before treating the scheduler as robust.

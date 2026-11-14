# Sprint 5A - C process table extraction

The existing kernel/process.c was not linked, while src/main.c contained duplicate process table functions. The build now links kernel/process.c, and main.c calls the external functions: process_current_slot, process_slot_address, process_find_pid, and process_next_runnable.

process_reap_slot stays in main.c because it releases descriptors before clearing the PCB. Assembly register save/restore is unchanged.

## Verification

- Rebuilt missing runtime/libt32/build/libt32.a.
- make kernel: PASS; linked build/blackjack.bin.
- Disposable Guppy image dev/sprint5a-test.script created build/sprint5a-test.img, converted to build/sprint5a-test.vhd. Existing VM1/VM2 images untouched.
- python tests/test_sprint5a_boot.py: PASS, rebuilt kernel boots, mounts EXT2, reaches shell, echoes SPRINT5A.
- tests/test_pid_sequence.py: PASS against EXISTING build/blackjack.vhd; baseline only.

## Cleanup

- t32-cc currently rejects #include and #define in kernel/process.c; temporary numeric ABI values mirror include/process.h.
- Split descriptor cleanup from pure PCB reap in a later sprint.
- Move yield/wait/exit policy out of main.c; then integrate kernel/user stack context switching.
- Git reports the Blackjack distro tree as untracked; do not bulk-add or commit it without review.

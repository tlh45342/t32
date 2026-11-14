# Sprint 5D - Split stack metadata (first stage)

Implemented: PCB reserved offsets 148, 152, 156 are now named kernel_sp, user_sp, stack_flags in include/process.h; kernel/process.c exposes process_kernel_sp, process_user_sp, process_stack_flags, process_set_stack_context. Setters reject invalid slots, negative and unaligned SPs. process_clear_slot resets metadata on reap. No PCB size change; assembly context ABI unchanged.

Verification: make kernel PASS; rebuilt disposable build/sprint5d-test.vhd; python tests/test_sprint5d_process.py PASS (EXT2, shell, getpid 6 and 9, echo). Existing VM disks untouched.

CRITICAL: split exception stacks NOT enabled in Blackjack. Current start.s saves register frames on the active stack and restores a synthetic IRET frame. Before enabling split stacks, design the per-process kernel stack address layout, initialize each KSP before user entry, save outgoing USP on yield/wait/exit, restore incoming USP before IRET, and validate KSP behavior in VM exception_pop_frame (which currently overwrites kernel_sp after IRET). Switching banks while executing from a banked kernel stack must be prohibited. Add real yield/wait/exit/nested-exception tests and test that stale stack metadata never survives slot reuse.

This sprint establishes storage and lifecycle only; it is not yet a functioning per-process kernel-stack migration.

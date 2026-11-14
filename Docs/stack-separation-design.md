# T32 user/kernel stack separation — implementation contract

Status: proposed; implementation not yet enabled.

## Existing behavior (verified)

- r15 is the architectural stack pointer.
- SVC/IRQ currently push a 12-byte exception frame onto r15 before entering the vector.
- IRET pops that frame from r15.
- CONTROL bit 0 is IE; no supervisor state currently exists.
- Process banking covers [0x68000,0x7C000), not the existing Blackjack stacks.
- Blackjack assigns 2048-byte shared stack slots below 0x80000.

## Required migration order

1. Add explicit kernel/user stack context to the VM, preserving legacy exception behavior until opted in. The exception-entry path must select the kernel stack BEFORE writing the hardware frame. Nested exceptions must not swap back to user mode.
2. Add ISA regressions for SVC/IRET, IRQ, nested exceptions, user stack nearly exhausted, and saved register/flag restoration. Validate legacy tests unchanged.
3. Move Blackjack syscall and scheduler contexts onto dedicated unbanked kernel stacks. Blocking syscalls require persistent per-process kernel contexts, not one global stack. Audit all saved user pointers and bank transitions.
4. Expand process banking to [0x68000,0x80000) only after kernel code no longer executes on a user stack. Audit loader, device mapping, memory helpers, and bank allocation sizes.
5. Initialize each process user SP at aligned end of private bank. Add heap/stack collision detection and guard tests; remove 2 KB shared stack slots.
6. Rebuild and test spawn/wait/exit, pipe/dup2/inheritance, ls, echo, more, shell pipelines, and deliberate overflow.

## Critical invariants

- No exception frame is pushed on an exhausted user stack after stack separation is enabled.
- No kernel execution continues on a stack in a bank that may be switched.
- A kernel stack survives while its process blocks in a syscall.
- A process's user SP and user memory bank are restored together.
- IRET restores the correct interrupted mode, not unconditionally user mode.
- Memory bank switching is not memory protection; protection is separate future work.

## Current bug hypothesis

Stack overlap is credible but is not yet established as the sole cause of the pipeline hang: echo | more also hangs. Preserve diagnostics that distinguish stack faults from scheduler and FD bugs.
## Sprint 1 implementation (2026-11-10)

Implemented an opt-in split exception stack API in `vm/libt32vm/include/t32.h` and `src/t32.c`. SVC/IRQ entry can now switch to a configured kernel stack before saving the exception frame; IRET restores the user SP for user-origin exceptions. The existing behavior remains the default until a guest enables the feature. A regression in `vm/libt32vm/tests/test_libt32vm.c` executes SVC with user SP=4, verifies the frame is placed on the kernel stack, and verifies IRET restores SP and PC. `make test` passes.

This is a VM mechanism only, NOT a Blackjack migration. Outstanding before enabling in Blackjack: per-process persistent kernel SP/context management, nested IRQ/SVC regression tests, bank-transition audits, expanded process banking, and stack guards. The new opt-in API must not be enabled in production guests until those are completed.

## Sprint 2: nested SVC and stack-context API

Added `t32_stack_context_t`, `t32_get_stack_context`, and `t32_set_stack_context` to the VM's opt-in split-stack interface. The test suite now covers nested SVC entry, nested IRET returning to the kernel stack, outer IRET returning to the user stack, and saving/restoring a suspended kernel stack context. `make test` passes. This is a host-side VM API; Blackjack guest scheduler integration is not implemented.

Remaining: IRQ-specific nested regressions, stack-context lifetime and validation review, guest-visible kernel stack setup/context switching, and actual process bank expansion. In particular, the current API alone cannot replace the guest's saved register/PC scheduling context.

## Sprint 3 investigation and IRQ regression (2026-11-10)

Inspected Blackjack `src/start.s` and `src/main.c`. The current guest scheduler saves register frames and IRET frames on the same r15 stack; `blackjack_sched_{yield,wait,exit}_prepare` returns the next process's saved stack pointer and the assembly restores that stack. `process_stack_top(slot)` still assigns 2048-byte shared slots outside the process bank. This is not compatible with simply turning on the host-only split-stack API: the scheduler must switch both the saved kernel frame and the VM's retained user/kernel SP and mode together. The current API is host-only, not accessible to guest assembly; a guest-visible, architected kernel-stack configuration/context-switch mechanism must be designed and tested first. Do NOT simply expand banking or enable the feature in Blackjack.

Added VM timer IRQ regression: with user SP=4, guest enables IRQ, timer interrupts, vector executes IRET, and user SP/PC survive. `make -C vm/libt32vm test` passes. The initial assertion incorrectly expected the VM to remain in kernel mode after the vector's IRET; corrected to expect user mode and PC=0x104. This verifies full IRQ entry/return, but not an IRQ interrupted during an active kernel syscall.

Next integration design: choose guest-visible supervisor stack register(s) and a process-context switch contract that cannot desynchronize the active r15 from the VM's stored user SP. Preserve each blocked process's saved kernel frame and user SP, and test cross-bank switching and nested exceptions before changing Blackjack's process stacks.

## Sprint 4: guest-visible supervisor stack registers (2026-11-10)

Added `T32_SYSREG_KSP=4` and `T32_SYSREG_USP=5` in `vm/libt32vm/include/t32.h` and MRS/MSR support in `src/t32.c`. A guest can write KSP once to opt in to split exception stacks, then use USP from kernel mode to change the user stack pointer that IRET restores. Once enabled, KSP and USP writes are restricted to kernel mode; writes validate alignment and kernel-stack RAM range. Existing CONTROL/STATUS/VBR/CAUSE selectors are unchanged. Tests cover guest MSR KSP, SVC entry, guest MSR USP, and IRET returning with the new user SP. `make -C vm/libt32vm test` passes.

**Limitations:** This is a guest-visible mechanism, not a completed Blackjack migration. First KSP activation is a bootstrap exception to the supervisor-only write rule, so it is NOT a security boundary; there is no full privilege enforcement yet. Context-switch integration must save the outgoing USP and restore incoming USP alongside the saved kernel frame and bank, and must arrange a valid kernel stack per process. Also add assembler/toolchain regression and nested IRQ coverage before enabling in Blackjack. No changes to Blackjack scheduler or process banking in this sprint.

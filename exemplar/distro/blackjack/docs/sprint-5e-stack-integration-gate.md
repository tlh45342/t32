# Sprint 5E - Split-stack integration gate

## Checks completed

- `python tests/test_process_stack_abi.py` PASS: host C static assertions verify process_t size 160 and all important PCB field offsets, including KSP=148, USP=152, FLAGS=156.
- `make test` in O:/t32/vm/libt32vm PASS: 23/23, including nested SVC/IRET, timer IRQ, guest KSP/USP and suspended context restoration.
- Sprint 5D disposable Blackjack boot remains the most recent guest integration baseline; this sprint does not enable split stacks.

## Blocking design issue

The current Blackjack context-switch path stores synthetic user IRET frames and all saved general registers on the active user stack. When split stacks are enabled, SVC pushes its frame on KSP, and the scheduler saves its registers there. The outgoing process must retain KSP and USP independently; the incoming process must have its own valid kernel frame and USP before IRET. Merely setting MSR KSP in start.s would corrupt context switching. The VM's exception_pop_frame also updates machine->kernel_sp after popping the frame; tests must prove it corresponds to the incoming process's kernel stack after each switch.

Before activation: choose a fixed, unbanked kernel-stack region that does not overlap kernel text/data/BSS, disk buffers, process table, application images, or bank windows. Reserve a guarded stack per PCB slot; create first-user synthetic kernel frames, then update yield/wait/exit assembly and C policy together. Test context switches across distinct KSP/USP values, nested exceptions, wait/exit and slot reuse. Do not change VM1/VM2 VHDs until disposable images pass.

## Scope

This is a validation and design-gate sprint, not completed split-stack activation. No runtime ABI or emulator behavior was changed.

# Sprint 5B - C scheduler extraction

The yield, wait, and exit preparation routines now live in kernel/scheduler.c and are linked as build/scheduler.o. src/main.c keeps external declarations. src/start.s remains responsible for saving/restoring machine registers and IRET.

Verification: make kernel PASS; rebuilt disposable build/sprint5b-test.vhd from current build/blackjack.bin; tests/test_sprint5b_boot.py PASS; tests/test_sprint5b_process.py PASS (two getpid commands returned 6 then 9, echo SCHED5B). Existing VM1/VM2 disks were not replaced.

Limitations: this is a source ownership refactor, not yet a redesigned scheduler or kernel stack migration. Scheduler functions still use raw PCB offsets and raw memory writes; next refactor should use shared process ABI helpers, isolate descriptor cleanup, then introduce per-process stack context. t32-cc preprocessing remains a separate blocker.

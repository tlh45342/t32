# T32 Execution Efficiency — preliminary measured study
Date: 2026-11-08
Scope: live O:\\t32 tree; no ISA or compiler production modifications.

## Source inspection
- ISA opcodes: vm/libt32vm/include/t32_opcodes.h
- CPU and status contract: vm/libt32vm/include/t32.h
- Interpreter: vm/libt32vm/src/t32.c
- CPU flags C/Z/N/V persist and are exposed via MRS/MSR STATUS and exception frames.
- JZ/JNZ test a register, not STATUS.
- ADD/SUB calculate all four arithmetic flags; MOVI and logical operations also update status.
- Main execution path: timer/IRQ check, fetch_u32 via generic memory API, decode, encoding-mask validation, switch dispatch, execute.
- Immediate ADDI and JZ fetch an extra 32-bit extension word.
- LDW uses generic memory API, so fast-path RAM access is a potential optimization to test, not a demonstrated speedup.

## Reproducible baseline microbenchmark
Source: tests/performance/execution-study/microbench.c
Build from its directory:
gcc -O2 -I../../../vm/libt32vm/include microbench.c ../../../vm/libt32vm/lib/libt32vm.a %USERPROFILE%/.local/lib/libvdisk.a %USERPROFILE%/.local/lib/libsy.a -lws2_32 -o microbench.exe
microbench.exe

Each case runs 6,000,000 guest instructions through t32_run, with seven trials and a median CPU-time result. A short loop executes the target operation and a JMP back; thus every measurement INCLUDES JMP, fetch, and dispatch costs, and differs in the number of extension-word fetches. NOP and other operations are not standalone costs. All runs checked guest instruction counts and return status.

| Loop | Median CPU seconds | Million guest instructions/s |
|---|---:|---:|
| NOP + JMP | 0.190 | 31.58 |
| ADD + JMP | 0.196 | 30.61 |
| CMP + JMP | 0.188 | 31.91 |
| LDW + JMP | 0.236 | 25.42 |
| ADDI + JMP | 0.238 | 25.21 |
| JZ (not taken) + JMP | 0.241 | 24.90 |

Interpretation: extra extension fetch and generic memory access are worth profiling. CMP is not measurably slower than ADD in this test; therefore flag arithmetic is NOT YET proven to be a major bottleneck. Timing differences are descriptive, not causal, because instruction mix, extension words and memory paths differ. Host CPU-time, not wall-clock, was measured with C clock(). A more rigorous next experiment needs paired A/B interpreter variants and wall-clock/QPC timings.

## Validation and repository limitations
- Existing libt32vm smoke suite: 23/23 PASS when manually linked with -lws2_32.
- Existing vm/libt32vm/Makefile test target omits $(SOCKLIBS), causing Windows unresolved Winsock symbols.
- Root O:\\t32/Makefile currently contains x86 project targets and does not represent a valid T32 root build/test orchestration.
- tests/run_tests.py currently reports missing O:\\t32/t32-cc executable despite installed t32-cc in PATH.
- Git worktree already has numerous modified/untracked files. None of those production files were modified for this study.

## Ranked experimental program
1. Build correct and stable T32 baseline: repair test orchestration in a separate approved change; collect real compiled C workload traces and time distributions.
2. A/B test fast RAM instruction fetch against current generic t32_read_memory path, retaining MMIO and fault semantics.
3. A/B test flag-light arithmetic against exact STATUS/exception compatibility requirements; avoid deleting architectural flags prematurely.
4. Implement base+signed-offset load/store in a feature branch; compare old/new compiler output and real execution time, not only instruction count.
5. Implement explicit register-result comparisons (signed/unsigned/equality) and benchmark against CMP/MRS and compiler-generated alternatives.
6. Improve t32-cc register allocation, then remeasure instruction mix before committing to additional opcodes.
7. Investigate compact immediates, indirect calls, memory fill/copy only after measured traces establish their value.

## Unproven
- The third-party estimate of 56% fewer guest instructions is not a measured host speedup.
- No new ISA candidate has been implemented or timed here.
- These microbenchmarks do not establish performance on Blackjack or O:\\local workloads.

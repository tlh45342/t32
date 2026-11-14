# T32 Performance Laboratory — A/B experiment 01

This directory contains an isolated experiment. It does not edit production VM, compiler, assembler or ISA files.

## Build and run (Windows)
From this directory:
```
python compare.py --run
```
The script compiles the *current* vm/libt32vm/src/t32.c twice, once unmodified and once with a generated fast-fetch change. Outputs are in build/. Both versions execute exactly the same microbench.c program. Requires GCC, Python, installed vdisk and sy libraries.

## Experiment 01: fast instruction fetch
The candidate adds a RAM-only shortcut to fetch_u32(), preserving the existing general memory path for out-of-range, MMIO and banked process-window addresses. This is a *candidate* and requires further semantic regression tests, including unusual memory sizes and bank transitions.

Measured on User-PC, 2026-11-08: 6 million guest instructions per workload, seven CPU-time trials, median shown. Every workload includes a loop-back JMP; values are NOT isolated instruction latencies.

| Workload | Baseline MIPS | Candidate MIPS | Ratio |
|---|---:|---:|---:|
| NOP | 33.520 | 67.416 | 2.01 |
| ADD | 31.579 | 75.000 | 2.38 |
| CMP | 32.086 | 72.289 | 2.25 |
| LDW | 26.549 | 70.588 | 2.66 |
| ADDI | 25.862 | 63.830 | 2.47 |
| JZ | 25.316 | 66.667 | 2.63 |

The test was performed before an additional defensive MMIO-address guard was added to the candidate; rerun before using numbers for acceptance. The existing VM smoke suite (23/23) also passed when compiled with the fast-fetch macro, but it is not a complete instruction/memory regression suite.

## Next experiments, independently gated
- 02 flag-light: compare existing arithmetic flag updates with compatible selective computation; validate MRS/MSR and exception frames.
- 03 base+offset: add opcodes, assembler encoding, VM execution and compiler emission, with displacement/fault regression tests.
- 04 register comparisons: equality, signed and unsigned ordering; validate corner cases and Boolean semantics.
- 05 short immediates: measure fetch-word and dispatch reduction.
- 06 register allocation: same ISA, improved compiler allocation; evaluate code size and spills.
- 07 memory operations: memcpy/memset candidates, including overlap and MMIO safety.
- 08 integration: combine only individually validated wins, run compiled C and Blackjack workloads.

## Gates
For each experiment: same input program/source; identical observable result; full ISA regressions; median of repeated interleaved A/B runs; fetched words and guest instruction counts; measured host wall time; binary size. Do not treat the earlier 56% *estimated instruction-count* reduction as an actual host-speedup result.

## Known repository issues
The O:\\t32 root Makefile currently contains x86 targets; tests/run_tests.py assumes a t32-cc location not present in the tree; the VM's Windows smoke-test target lacks -lws2_32. These were not changed here. The original repository contains pre-existing uncommitted changes.

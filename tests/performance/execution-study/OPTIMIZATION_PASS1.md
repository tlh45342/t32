# T32+ — optimization pass 1: compiler selection and dynamic profiling
Date: 2026-11-08

## Scope
Changes in O:\t32\toolchain\t32-cc\src\t32-cc.c:
1. Emit SEQ/SNE for equality and inequality.
2. Emit SLT/SLE for signed comparisons; swap operands for > and >=. Direct comparisons avoid legacy multi-op sign handling and do not update flags.
3. Emit ADDS/SUBS for function stack-frame adjustments when 0..2047 bytes.
4. Emit LDWO/STWO for expression call scratch slots when <=2047 offset.
5. Emit ADDS for address-of local when offset <=2047.
6. Retain old sequences for large frame/offsets.

New test assets in tests/performance/execution-study:
- cc_comparisons.c — twelve signed/equality cases, including INT_MIN/INT_MAX, expected bitmask 63.
- dynamic_profile.c — per-executed-opcode diagnostic profiler using public VM API, with executed instruction-word count.
- run_cc_sample.c — accepts expected return value argument.
- implement_comparisons.py, implement_short.py — one-shot patch records, do not rerun after application.

## A/B method
Baseline: previously installed C:\Users\User\.local\bin\t32-cc.exe 0.26.3; baseline compiler emits legacy ISA.
Optimized: O:\t32\toolchain\t32-cc\t32-cc.exe 0.26.3 (rebuilt source).
Assembler/linker for optimized build: O:\t32\toolchain\t32-as and t32-ld prepended to PATH.
Both outputs run with same O:\t32\vm\libt32vm\lib\libt32vm.a.
Baseline installed compiler has same version string but different generated code; label by executable path, not version number.
Both programs HALT and return expected values. Dynamic profiling performs one memory read and one t32_step per executed instruction; DO NOT use its wall time to compare execution performance.

| Test | Metric | Baseline | Optimized | Reduction |
|---|---|---:|---:|---:|
| cc_comparisons.c (return 63) | executed instructions | 249 | 93 | 62.65% |
| cc_comparisons.c | executed fetch words | 333 | 119 | 64.26% |
| cc_comparisons.c | flat binary bytes | 1592 | 592 | 62.81% |
| cc_sample.c (return 12) | executed instructions | 23 | 15 | 34.78% |
| cc_sample.c | executed fetch words | 32 | 18 | 43.75% |
| cc_sample.c | flat binary bytes | 124 | 68 | 45.16% |

### Dynamic histogram, optimized comparison test
LDWO 31 (33.33%), STWO 12 (12.90%), JZ 12 (12.90%), MOVI 13 (13.98%), ADD 6 (6.45%), SLT 4 (4.30%), SLE 4 (4.30%), SEQ 2 (2.15%), SNE 2 (2.15%), CALL 1, RET 2, SUB 1, ADDS 1, SUBS 1, HALT 1. Total 93.

### Dynamic histogram, baseline comparison test
MOVI 69, LDW 31, STW 12, ADD 40, SUB 13, AND 16, OR 12, XOR 18, NOT 8, SHR 12, JZ 12, CALL 1, RET 2, SUBI 1, ADDI 1, HALT 1. Total 249.

## Interpretation
The dominant optimized comparison instructions are local variable memory accesses: LDWO+STWO=43/93=46.2% of executed instructions. Next prioritize register allocation and local-value lifetime analysis rather than inventing another load/store opcode. MOVI and JZ each contribute 12-14%, so immediate selection and branch encoding are also relevant.
No claim of runtime speedup is made: fewer guest instructions do not guarantee faster host interpreter time.

## Remaining issues / verification gates
- Compiler build still reports three unused legacy comparison helpers. Remove only after wider compiler regression and ABI review.
- Signed vs unsigned comparison semantics must be verified against C type rules; current compiler uses signed selection for comparison expressions, as its old implementation did.
- Full Blackjack / algorithms regression has NOT been run. This is targeted end-to-end testing.
- Test invalid encodings, imm12 endpoints, aliasing, MMIO, large stack offsets, nested calls, and object relocations.
- Implement a true guest instruction-count + host-time benchmark on larger C programs with repeated uninstrumented t32_run.
- Dynamic profiler currently samples guest instruction words through public t32_read_memory; this is diagnostic and can perturb I/O and timing. For production instrumentation add counters inside VM decode with a compile-time switch.
- Do not change installed compiler/assembler yet: old installed assembler does not recognize new opcodes.
- Static instruction_histogram.py only valid on pure code-only flat binaries, not mixed code/data images.

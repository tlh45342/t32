# T32+ implementation and instruction-use study — 2026-11-08

## Changes made
- vm/libt32vm/include/t32_opcodes.h and src/t32.c: 10 new opcodes 0x34..0x3D.
- toolchain/t32-as/src/t32-asm.c: both flat binary and object encoders support all ten mnemonics; signed immediate bounds -2048..2047.
- toolchain/t32-cc/src/t32-cc.c: local word load/store use LDWO/STWO when offset <= 2047; larger offsets retain old addressing.
- tests/performance/execution-study: source tests, assembly samples, compiler sample, run harness, static histogram script.
- t32-ld and t32-nm were verified with an object using all ten opcodes; no source changes required for this no-relocation sample.

## Verification performed
1. VM library rebuilt with -Wall -Wextra -Wpedantic; ten new opcode execution cases PASS 10/10.
2. t32-as rebuilt; -f bin and -f obj compiled new instruction sample.
3. t32-ld linked object; t32-nm displayed _start; linked bytes identical to flat binary (60 bytes).
4. t32-cc rebuilt; sample C compiled to assembly with LDWO/STWO (three loads, three stores).
5. Updated assembler and linker built sample C into 76-byte flat image. Direct VM execution returned r0=12 and HALT, count=15.
6. Installed t32-as in PATH is older and fails on new mnemonics. During C build, local freshly built t32-as directory was prepended to PATH. Do not assume installed toolchain is updated.

## Static instruction histogram — sample compiled C
Decoded 76 bytes (text only in this sample), 14 static instructions, 19 fetch words.
| Mnemonic | Count | % |
|---|---:|---:|
| STWO | 3 | 21.43 |
| LDWO | 3 | 21.43 |
| RET | 2 | 14.29 |
| MOVI | 2 | 14.29 |
| CALL | 1 | 7.14 |
| SUBI | 1 | 7.14 |
| ADD | 1 | 7.14 |
| ADDI | 1 | 7.14 |

This tiny program is not representative of a larger workload. Static histogram counts instruction sites, NOT dynamic execution frequency. For general binaries containing data, disassembly must be section-aware; raw linear decoding can misclassify embedded data. Real profiling should instrument t32_step opcode counts or use execution traces, with timing disabled during instrumentation.

## Opportunities visible in the sample
- The remaining SUBI/ADDI extension-word operations in function prologue/epilogue could become ADDS/SUBS when stack adjustment fits imm12.
- Comparison codegen still emits legacy multi-instruction Boolean sequences. Teach compiler to use SEQ/SNE/SLT/SLTU/SLE/SLEU with explicit signedness.
- Compiler currently uses stack slots for locals; register allocation could eliminate LDWO/STWO entirely in simple expressions.
- Consider inlining, constant folding, frame elimination, shorter branch encodings, faster RAM fetch, and host interpreter dispatch independently.
- Dropping flags globally requires an ABI/STATUS/exception-frame change; new opcodes are flag-neutral, old instructions retain legacy behavior.

## Limitations
- New instructions have only initial targeted tests; invalid encoding, signed-boundary, MMIO and banked-memory tests not complete.
- Existing full suite and Blackjack have not been rerun.
- No runtime speedup attributable to new opcodes has yet been measured.
- Fast-fetch remains isolated in compare.py and has not been merged into production.
- Compiler comparisons, register allocation, short-immediate general selection, and branch encoding are not implemented yet.
- Root Makefile is currently x86-oriented and installed t32-as is stale.

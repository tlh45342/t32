# T32+ after-action verification — 2026-11-08

## Summary
This is an execution-based review of the new opcodes and compiler instruction selection. Existing user modifications elsewhere in O:\t32 were preserved; installed tools were not replaced.

## Completed regression checks
- T32+ VM edge_regression.c: 69/69 checks passed. Signed/unsigned comparisons, INT_MIN/MAX, flags unchanged, imm12 -2048/+2047, memory fault paths, invalid encoding.
- assembler_boundaries.py: 16/16 accepted/rejected correctly across -f bin and -f obj.
- tests/algorithm: 20/20 tests passed, forcing rebuild with local new assembler.
- vm/libt32vm smoke validation: 23/23 passed.
- validation/control-flow: all 7 test directories passed after fixing pre-existing wrong expected count in 06-backward-jmp from 15 to 14. The loop executes 2 MOVI + 3 ADDI + 3 SUBI + 3 JZ + 2 JMP + 1 HALT = 14.
- C compiler differential test: 178 candidate C programs selected; 175 compiled with both old and new compiler and halted with identical r0 results, 0 differences. 3 candidates did not compile in both configurations; not counted as passes. Baseline executable C:\Users\User\.local\bin\t32-cc.exe, new executable O:\t32\toolchain\t32-cc\t32-cc.exe; same VM used for both.
- Removed three unused legacy comparison helpers in t32-cc; clean -Wall -Wextra -Wpedantic build, then comparison sample returned 63.
- Test programs return 12 (arithmetic), 63 (comparison), 100000 (loop), and HALT as expected.

## Performance
Compiler C loop: int i=0,sum=0; while(i<100000){sum++;i++;} return sum;
Both images run on identical VM implementation. CPU time via clock(), 20 runs each, includes VM reset/load each run. Each test repeated in reverse order to control ordering effects.

| Measurement | Baseline | Optimized |
|---|---:|---:|
| Guest instructions across 20 runs | 48,000,520 | 26,000,300 |
| CPU seconds first order (optimized then baseline) | 1.838 | 1.115 |
| CPU seconds reverse order (baseline then optimized) | 1.897 | 1.165 |
| Approx. CPU time reduction | - | 38.6% to 39.3% |
| Guest instruction reduction | - | 45.83% |

Tiny-program timing is misleading: 10,000 repetitions of comparison example took baseline 2.314s vs optimized 2.400s because repeated 1MiB VM resets and file loads dominate. Use long-running guest workload to measure interpreter impact, and separately measure startup/reset.

Prior compiler comparison microbenchmark: 249->93 executed guest instructions, 333->119 fetch words, 1592->592 bytes; simple arithmetic 23->15 instructions, 32->18 words, 124->68 bytes. These counts remain valid.

## Problems found and reaction
1. Compiler's legacy golden-assembly suite fails at local_x because expected exact old instruction selection. New code is semantically validated by differential tests, but golden baselines and instruction-specific assertions need deliberate migration; DO NOT claim make test passes.
2. validation/Makefile calls t32-asm by default but installed binary is t32-as; direct make test failed due missing tool. Workaround: make test ASM=O:/t32/toolchain/t32-as/t32-as.exe. Fix command naming/Makefile in separate cleanup.
3. Backward-jmp validation incorrectly expected 15 instructions. Corrected to 14 and reran all seven control-flow directories PASS.
4. Full Blackjack boot and application workload regression not yet run. Differential harness excludes programs needing OS I/O, and a few cases cannot be compiled.
5. C type semantics for unsigned relational operators still require a targeted compiler test; new SLTU/SLEU VM instructions are verified but compiler does not yet select them.
6. Host CPU speedup is workload-dependent; repeated benchmark runs support one loop result, not general 39% speedup.
7. Flags are preserved for new opcodes, while old arithmetic updates them. Removing flags globally remains a separate compatibility decision.

## Reproduction
cd O:\t32\tests\performance\execution-study
python assembler_boundaries.py
build\edge_regression.exe
python algorithm_regression.py
python differential.py
build\runtime_bench.exe build\baseline_loop.bin 100000 20
build\runtime_bench.exe build\cc_loop.bin 100000 20
cd O:\t32\validation
make test ASM=O:/t32/toolchain/t32-as/t32-as.exe

## Next engineering work
- Migrate the golden-assembly test expectations while retaining strict code-generation checks and independent behavioral assertions.
- Add independent expected outputs for a larger C corpus, especially unsigned, pointers, nested calls and MMIO.
- Register allocation/liveness to reduce LDWO+STWO; do not add instructions without a measured benefit.
- Dynamic histogram for larger Blackjack C workloads; compare guest instruction count and uninstrumented CPU time.
- Review fast fetch/decode and status flag costs in isolation.

# T32+ experimental ISA — Phase 1 (2026-11-08)

Implemented in:
- vm/libt32vm/include/t32_opcodes.h
- vm/libt32vm/src/t32.c

Opcodes: LDWO=0x34, STWO=0x35, SEQ=0x36, SNE=0x37, SLT=0x38, SLTU=0x39, SLE=0x3A, SLEU=0x3B, ADDS=0x3C, SUBS=0x3D.

Encoding: 32-bit little-endian word; opcode bits 31:24, rd bits 23:20, ra bits 19:16, rb bits 15:12, low 12 bits signed displacement for LDWO/STWO/ADDS/SUBS. The latter four use bits 11:0 for a two's-complement signed displacement (-2048..2047), no extension word. For STWO, rd identifies the value register. For register comparisons, rd,ra,rb are operands, low 12 bits reserved zero.

Comparisons return 0 or 1 in rd and do not modify flags. The new short-immediate arithmetic also does not modify flags. Existing arithmetic and STATUS behavior remains unchanged. This is deliberate: removing legacy flag semantics requires a separately gated ABI/exception-frame compatibility decision.

Validation: tests/performance/execution-study/test_t32plus.c — ten initial opcode execution cases, PASS 10/10. Does not yet cover invalid encodings, boundary offsets, MMIO, all register aliases, overflow or full toolchain assembly/linking.

Known incomplete integration:
- t32-as has both flat-binary and relocatable-object assembly paths; neither has yet been updated to accept the new mnemonics.
- t32-cc has not yet been changed to select these instructions.
- t32-ld and t32-nm have not been verified for any required changes.
- Root regression orchestration remains impaired by x86 Makefile contamination.
- Fast-fetch is still an isolated candidate under execution-study; not installed into production.
- Do not call this a completed T32+ compiler or a proven application speedup.

Recommended next gates: assembler binary and object encoding tests, linker/relocation verification, compiler codegen for address offsets and comparisons, full ISA regression, host-time A/B comparison on compiled C programs.

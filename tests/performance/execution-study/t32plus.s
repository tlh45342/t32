.section .text
.global _start
_start:
    movi r2, 1024
    movi r3, 305419896
    stwo r3, r2, -4
    ldwo r4, r2, -4
    seq r5, r4, r3
    sne r6, r4, r2
    slt r7, r2, r3
    sltu r8, r2, r3
    sle r9, r2, r3
    sleu r10, r2, r3
    adds r11, r2, -3
    subs r12, r2, 2047
    halt

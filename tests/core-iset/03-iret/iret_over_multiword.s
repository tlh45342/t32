.org 0x1000
movi r15, 0x3000
movi r0, target
push r0
movi r1, 0
push r1
movi r2, 0
push r2
iret
movi r4, 1
movi r5, 2
target:
movi r6, 42
halt

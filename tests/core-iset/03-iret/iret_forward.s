.org 0x1000
movi r15, 0x3000
movi r0, target
push r0
movi r1, 0
push r1
movi r2, 0
push r2
iret
halt
target:
movi r3, 42
halt

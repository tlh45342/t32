.org 0x1000
movi r15, 0x3000
movi r7, 0xabcdef01
movi r0, target
push r0
movi r1, 0x0f
push r1
movi r2, 1
push r2
iret
halt
target:
mrs r8, status
mrs r9, control
halt

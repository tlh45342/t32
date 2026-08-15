.org 0x1000
movi r0, 0
movi r1, 1
cmp r0, r1
mrs r2, status
mrs r3, control
mrs r4, vbr
halt

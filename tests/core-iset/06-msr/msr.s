.org 0x1000
movi r0, 0xffffffff
msr control, r0
mrs r1, control
msr status, r0
mrs r2, status
movi r3, 0x1234567b
msr vbr, r3
mrs r4, vbr
msr status, r0
halt

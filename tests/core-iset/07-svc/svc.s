.org 0x1000
movi r15, 0x3000
movi r1, handler
msr vbr, r1
movi r3, 1
msr control, r3
movi r0, 42
movi r2, 0x0f
msr status, r2
svc
mrs r8, status
mrs r9, control
halt

handler:
mrs r4, control
mrs r5, status
movi r6, 0
msr status, r6
movi r11, 0xdeadbeef
iret

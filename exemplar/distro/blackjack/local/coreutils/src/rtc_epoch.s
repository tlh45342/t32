; Unsigned RTC seconds split into signed-safe days and seconds.
; r0 = days pointer; r1 = seconds pointer. Clobbers r0-r6.
.section .text
.global rtc_split
rtc_split:
    movi r2, 0x90003008
    ldw r3, [r2]
    movi r4, 86400
    divu r5, r3, r4
    mul r6, r5, r4
    sub r6, r3, r6
    stw r5, [r0]
    stw r6, [r1]
    movi r0, 0
    ret

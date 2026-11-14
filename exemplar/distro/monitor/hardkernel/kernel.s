; EXT2 single-indirect regression payload.
; Linked/assembled for the BIOS application slot at 0x00040000.
; The fixture builder pads this image so byte offset 60000 contains 0xA5.
.org 0x00040000
start:
    movi r1, 0x0004EA60
    ldb  r2, [r1]
    movi r3, 0xA5
    xor  r2, r2, r3
    jnz  r2, marker_bad

    movi r4, 0x90000190
    movi r0, msg_ok
    call print_string
    ret

marker_bad:
    movi r4, 0x90000190
    movi r0, msg_bad
    call print_string
    ret

print_string:
    ldb  r1, [r0]
    jz   r1, print_done
    stb  r1, [r4]
    addi r0, r0, 1
    addi r4, r4, 1
    jmp  print_string
print_done:
    ret

msg_ok:
    .ascii "EXT2 INDIRECT LOAD TEST PASS"
    .byte 0
msg_bad:
    .ascii "EXT2 INDIRECT LOAD TEST FAIL"
    .byte 0

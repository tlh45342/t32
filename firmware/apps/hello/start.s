; T32 flat application startup v0.1
; Linked at the fixed application slot 0x00040000.
; Stage3 enters with CALL, so RET returns to the monitor loader.
.section .text
.global _start
.extern main

_start:
    call main
    ret

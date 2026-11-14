; Blackjack/x86 Phase 4 kernel-entry proof.
; This is a separate flat file in EXT2 at /boot/kernel. Stage 2 loads it at
; physical 0x10000 and transfers control to 1000:0000.

cpu 8086
bits 16
org 0

start:
    cli
    mov ax, 0x1000
    mov ds, ax
    mov es, ax
    xor ax, ax
    mov ss, ax
    mov sp, 0x7A00
    sti

    mov si, banner
.print:
    lodsb
    or al, al
    jz .halt
    mov ah, 0x0E
    xor bx, bx
    int 0x10
    jmp .print
.halt:
    hlt
    jmp .halt

banner:
    db 13,10,"BLACKJACK/X86 KERNEL 0.0.2",13,10
    db "Loaded from EXT2 /boot/kernel",13,10,0

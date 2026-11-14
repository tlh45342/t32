; Blackjack/x86 Stage 1 - GPT-safe MBR bootstrap.
; Guppy installs this into MBR bytes 0..445 while preserving the PMBR table.
; BIOSBOOT begins at LBA34. Stage 1 deliberately knows only where Stage 2
; begins and how many bootstrap sectors to read; GPT/EXT2 belong to Stage 2.

cpu 8086
bits 16
org 0x7C00

STAGE2_OFF     equ 0x8000
STAGE2_SECTOR  equ 35       ; CHS 0/0/35 == LBA34
STAGE2_SECTORS equ 4

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [boot_drive], dl

    mov bx, STAGE2_OFF
    mov ax, 0x0200 + STAGE2_SECTORS
    mov cx, STAGE2_SECTOR
    xor dh, dh
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    mov dl, [boot_drive]
    jmp 0x0000:STAGE2_OFF

disk_error:
    mov si, msg_error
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

boot_drive: db 0
msg_error: db 13,10,"BLACKJACK: STAGE2 READ ERROR",13,10,0

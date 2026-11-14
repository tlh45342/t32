; Blackjack/x86 Stage 2 bootloader 0.0.1
; Loaded by the MBR bootstrap at 0000:8000 from the raw BIOSBOOT partition.
; Uses BIOS INT 13h AH=42h to discover GPT, walk the minimal EXT2 root/boot
; directories, load /boot/kernel as a file, then transfer to 1000:0000.

cpu 8086
bits 16
org 0x8000

BUF        equ 0x5000
KERNEL_SEG equ 0x1000

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7A00
    sti
    mov [boot_drive], dl

    mov si, msg_stage2
    call puts

    ; Phase 2: read GPT header at LBA1 and validate "EFI PART".
    mov ax, 1
    xor dx, dx
    mov cx, 1
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_1
    jmp fail_disk
.near_1:
    mov si, BUF
    mov di, gpt_sig
    mov cx, 8
    call memeq
    jnc .near_2
    jmp fail_gpt
.near_2:

    ; Read first four sectors of the GPT entry array (LBA2).  Search the
    ; UTF-16LE partition name for BLACKJACK. Entries are 128 bytes.
    mov ax, 2
    xor dx, dx
    mov cx, 4
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_3
    jmp fail_disk
.near_3:
    mov bx, BUF
    mov cx, 16
.gpt_next:
    push cx
    push bx
    mov si, bx
    add si, 56
    mov di, name_blackjack
    mov cx, 9
.gpt_name_loop:
    mov al, [si]
    cmp al, [di]
    jne .gpt_no
    cmp byte [si+1], 0
    jne .gpt_no
    add si, 2
    inc di
    loop .gpt_name_loop
    pop bx
    pop cx
    mov ax, [bx+32]
    mov [root_lba], ax
    mov ax, [bx+34]
    mov [root_lba+2], ax
    mov si, msg_gpt
    call puts
    jmp gpt_found
.gpt_no:
    pop bx
    pop cx
    add bx, 128
    loop .gpt_next
    jmp fail_gpt

gpt_found:
    ; Phase 3: EXT2 superblock begins 1024 bytes into the partition.
    mov ax, [root_lba]
    mov dx, [root_lba+2]
    add ax, 2
    adc dx, 0
    mov cx, 2
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_4
    jmp fail_disk
.near_4:
    cmp word [BUF+56], 0xEF53
    je .near_5
    jmp fail_ext2
.near_5:
    cmp word [BUF+24], 2       ; log2(block size / 1024): require 4096
    je .near_6
    jmp fail_ext2
.near_6:
    cmp word [BUF+88], 128     ; inode size (high half of s_inode_size area is unused)
    je .near_7
    jmp fail_ext2
.near_7:

    ; Group descriptor table is filesystem block 1 for 4 KiB EXT2.
    ; bg_inode_table is dword at descriptor offset 8.
    mov ax, [root_lba]
    mov dx, [root_lba+2]
    add ax, 8
    adc dx, 0
    mov cx, 1
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_8
    jmp fail_disk
.near_8:
    mov ax, [BUF+8]
    mov [inode_table_block], ax
    cmp word [BUF+10], 0
    je .near_9
    jmp fail_ext2
.near_9:

    ; Load first inode-table block. Our early boot tree's inodes live here.
    mov ax, [inode_table_block]
    call block_to_lba
    mov cx, 8
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_10
    jmp fail_disk
.near_10:

    ; inode #2 is root: offset (2-1)*128 = 128. i_block[0] at +40.
    mov ax, [BUF+128+40]
    cmp word [BUF+128+42], 0
    je .near_11
    jmp fail_ext2
.near_11:
    call block_to_lba
    mov cx, 8
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_12
    jmp fail_disk
.near_12:
    mov si, name_boot
    mov cl, 4
    call find_dirent
    jnc .near_13
    jmp fail_ext2
.near_13:
    mov [boot_inode], ax

    ; Reload inode table and fetch boot directory inode.
    mov ax, [inode_table_block]
    call block_to_lba
    mov cx, 8
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_14
    jmp fail_disk
.near_14:
    mov ax, [boot_inode]
    call inode_offset
    mov bx, ax
    mov ax, [BUF+bx+40]
    cmp word [BUF+bx+42], 0
    je .near_15
    jmp fail_ext2
.near_15:
    call block_to_lba
    mov cx, 8
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_16
    jmp fail_disk
.near_16:
    mov si, name_kernel
    mov cl, 6
    call find_dirent
    jnc .near_17
    jmp fail_ext2
.near_17:
    mov [kernel_inode], ax
    mov si, msg_ext2
    call puts

    ; Phase 4: fetch kernel inode, require a small direct-block flat image,
    ; then load its first 4 KiB block directly to 1000:0000.
    mov ax, [inode_table_block]
    call block_to_lba
    mov cx, 8
    mov bx, BUF
    xor di, di
    call disk_read
    jnc .near_18
    jmp fail_disk
.near_18:
    mov ax, [kernel_inode]
    call inode_offset
    mov bx, ax
    cmp word [BUF+bx+6], 0     ; i_size high word must be zero
    je .near_19
    jmp fail_kernel
.near_19:
    cmp word [BUF+bx+4], 4096
    jbe .near_20
    jmp fail_kernel
.near_20:
    mov ax, [BUF+bx+40]
    cmp word [BUF+bx+42], 0
    je .near_21
    jmp fail_kernel
.near_21:
    call block_to_lba
    mov cx, 8
    xor bx, bx
    mov di, KERNEL_SEG
    call disk_read
    jnc .near_22
    jmp fail_disk
.near_22:

    mov si, msg_kernel
    call puts
    mov dl, [boot_drive]
    jmp KERNEL_SEG:0x0000

; AX=filesystem block number (low 16), root_lba is 32-bit.
; Return DX:AX = absolute disk LBA. 4 KiB block = 8 sectors.
block_to_lba:
    xor dx, dx
    shl ax, 1
    shl ax, 1
    shl ax, 1
    add ax, [root_lba]
    adc dx, [root_lba+2]
    ret

; AX=inode number. Return AX=byte offset in first 4K inode-table block.
; This bootstrap intentionally supports the first 32 128-byte inodes only.
inode_offset:
    dec ax
    cmp ax, 31
    jbe .near_23
    jmp fail_ext2
.near_23:
    mov cl, 7
    shl ax, cl
    ret

; Find directory entry in the 4K block at BUF.
; SI=name, CL=name length. Return AX=inode, CF clear; CF set if absent.
find_dirent:
    mov [find_name], si
    mov [find_len], cl
    mov bx, BUF
.dir_loop:
    cmp bx, BUF+4096
    jae .not_found
    mov ax, [bx]
    or ax, [bx+2]
    jz .not_found
    mov dx, [bx+4]
    or dx, dx
    jz .not_found
    mov al, [bx+6]
    cmp al, [find_len]
    jne .advance
    push bx
    push dx
    mov si, [find_name]
    lea di, [bx+8]
    xor ch, ch
    mov cl, [find_len]
    call memeq
    pop dx
    pop bx
    jnc .found
.advance:
    add bx, dx
    jmp .dir_loop
.found:
    mov ax, [bx]
    clc
    ret
.not_found:
    stc
    ret

; Read CX sectors at DX:AX LBA into DI:BX using EDD packet.
disk_read:
    mov [dap_count], cx
    mov [dap_off], bx
    mov [dap_seg], di
    mov [dap_lba], ax
    mov [dap_lba+2], dx
    mov word [dap_lba+4], 0
    mov word [dap_lba+6], 0
    mov si, dap
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    ret

; Compare CX bytes DS:SI with DS:DI. CF clear equal, set different.
memeq:
.cmp_loop:
    mov al, [si]
    cmp al, [di]
    jne .different
    inc si
    inc di
    loop .cmp_loop
    clc
    ret
.different:
    stc
    ret

puts:
.next:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    xor bx, bx
    int 0x10
    jmp .next
.done:
    ret

fail_disk:
    mov si, msg_disk
    jmp fatal
fail_gpt:
    mov si, msg_bad_gpt
    jmp fatal
fail_ext2:
    mov si, msg_bad_ext2
    jmp fatal
fail_kernel:
    mov si, msg_bad_kernel
fatal:
    call puts
.halt:
    hlt
    jmp .halt

boot_drive: db 0
root_lba: dw 0,0
inode_table_block: dw 0
boot_inode: dw 0
kernel_inode: dw 0
find_name: dw 0
find_len: db 0

gpt_sig: db "EFI PART"
name_blackjack: db "BLACKJACK"
name_boot: db "boot"
name_kernel: db "kernel"
msg_stage2: db 13,10,"BLACKJACK BOOTLOADER 0.0.1",13,10,0
msg_gpt: db "GPT: BLACKJACK partition found",13,10,0
msg_ext2: db "EXT2: /boot/kernel found",13,10,0
msg_kernel: db "KERNEL: loading /boot/kernel",13,10,0
msg_disk: db "BOOT ERROR: disk read",13,10,0
msg_bad_gpt: db "BOOT ERROR: GPT",13,10,0
msg_bad_ext2: db "BOOT ERROR: EXT2",13,10,0
msg_bad_kernel: db "BOOT ERROR: kernel image",13,10,0

dap:
    db 0x10,0
dap_count: dw 0
dap_off: dw 0
dap_seg: dw 0
dap_lba: dw 0,0,0,0

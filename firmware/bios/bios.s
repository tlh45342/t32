; T32 BIOS 0.0.12
;
; First real disk bootstrap firmware.
;
; Boot contract:
;   - firmware executes at 0x00001000
;   - disk0 uses the synchronous 512-byte MMIO controller at 0x90001000
;   - disk0 may contain SIMPLE-FLAT v0.1 or the phase-3 whole-disk EXT2 fixture
;   - BOOT.BIN is located by scanning the fixed SIMPLE-FLAT directory
;   - BOOT.BIN is loaded at 0x00010000
;   - Bootinfo v0.2 is built at 0x00002000
;   - BIOS service ABI v0.1 exposes disk_read at fixed entry 0x00001008
;   - r0 points to Bootinfo when control transfers to 0x00010000
;
; SIMPLE-FLAT v0.1:
;   LBA 0      header
;   LBA 1..4   32 directory entries, 64 bytes each
;   LBA 8..    file data
;
; Disk MMIO:
;   +0x04 STATUS   bit0=attached, bit1=ready, bit2=error
;   +0x08 COMMAND  1=read
;   +0x0c LBA
;   +0x10 ERROR    0=none
;   +0x100 DATA    512-byte sector buffer

.org 0x00001000

; Reset entry is deliberately one fixed JMP instruction. This makes the first
; firmware service entry stable at 0x00001008 without requiring a linker.
start:
    jmp bios_start

; ---------------------------------------------------------------------------
; BIOS service ABI v0.1 -- disk_read
; Fixed entry: 0x00001008
;
;   r0 = disk number (disk0..disk3 are valid logical device numbers)
;   r1 = LBA
;   r2 = destination RAM address
;
; Return:
;   r0 = 0 success, 1 error
;
; Caller may assume r8-r14 are preserved. r0-r7 are volatile.
; The service copies exactly one 512-byte sector into guest RAM.
; ---------------------------------------------------------------------------
bios_service_disk_read:
    ; Select the requested logical disk.  The controller owns validation of
    ; the 0..3 device number.  Restore DISK0 before returning so legacy
    ; firmware/BOOT code keeps its historical default.
    movi r3, 0x9000101C
    stw  r0, [r3]

    movi r3, 0x9000100C
    stw  r1, [r3]
    movi r3, 0x90001008
    movi r4, 1
    stw  r4, [r3]

    movi r3, 0x90001010
    ldw  r4, [r3]
    jnz  r4, bios_service_disk_read_failed

    movi r3, 0x90001100
    movi r5, 512
bios_service_disk_copy:
    ldb  r6, [r3]
    stb  r6, [r2]
    addi r3, r3, 1
    addi r2, r2, 1
    subi r5, r5, 1
    jnz  r5, bios_service_disk_copy

    movi r3, 0x9000101C
    movi r0, 0
    stw  r0, [r3]
    ret

bios_service_disk_read_failed:
    movi r3, 0x9000101C
    movi r0, 0
    stw  r0, [r3]
    movi r0, 1
    ret

bios_start:
    ; CALL/RET use r15 as the stack pointer. Keep the small firmware stack
    ; below the BOOT.BIN load address.
    movi r15, 0x0000F000

    ; Clear the canonical 80x25 byte-per-cell text display.
    movi r4, 0x90000000
    movi r0, 32
    movi r1, 2000
clear_loop:
    stb  r0, [r4]
    addi r4, r4, 1
    subi r1, r1, 1
    jnz  r1, clear_loop

    ; BIOS banner. r4 is the display cursor used by print_string.
    movi r4, 0x90000000
    movi r0, msg_banner
    call print_string

    ; Require attached, ready disk0.
    movi r1, 0x90001004
    ldw  r2, [r1]
    movi r3, 3
    and  r2, r2, r3
    movi r3, 3
    xor  r2, r2, r3
    jnz  r2, no_disk

    ; READ LBA 0 (SIMPLE-FLAT header).
    movi r8, 0
    call disk_read_sector
    jnz  r0, disk_error

    ; Verify magic "SIMPLE-FLAT".  The guest is little-endian, so bytes
    ; 53 46 4C 54 appear as word 0x544C4653.
    movi r1, 0x90001100
    ldw  r2, [r1]
    movi r3, 0x544C4653
    xor  r2, r2, r3
    jnz  r2, probe_ext2_disk0

    ; Require SIMPLE-FLAT version 0.1.
    addi r1, r1, 4
    ldb  r2, [r1]
    jnz  r2, bad_format
    addi r1, r1, 1
    ldb  r2, [r1]
    movi r3, 1
    xor  r2, r2, r3
    jnz  r2, bad_format

    ; Require the canonical 512-byte sector size.
    movi r1, 0x90001108
    ldw  r2, [r1]
    movi r3, 512
    xor  r2, r2, r3
    jnz  r2, bad_format

    ; Validate the fixed v0.1 directory geometry, then read its LBA.
    movi r1, 0x90001114
    ldw  r9, [r1]
    movi r3, 32
    xor  r2, r9, r3
    jnz  r2, bad_format

    addi r1, r1, 4
    ldw  r2, [r1]
    movi r3, 64
    xor  r2, r2, r3
    jnz  r2, bad_format

    movi r1, 0x90001110
    ldw  r8, [r1]             ; current directory LBA

scan_directory_sector:
    jz   r9, boot_not_found
    call disk_read_sector
    jnz  r0, disk_error

    movi r5, 0x90001100       ; current directory entry
    movi r6, 8                ; entries in this directory sector

scan_directory_entry:
    jz   r9, boot_not_found

    ; Compare first eight bytes with "BOOT.BIN".
    ldw  r1, [r5]
    movi r2, 0x544F4F42       ; "BOOT"
    xor  r1, r1, r2
    jnz  r1, next_directory_entry

    addi r7, r5, 4
    ldw  r1, [r7]
    movi r2, 0x4E49422E       ; ".BIN"
    xor  r1, r1, r2
    jnz  r1, next_directory_entry

    ; Require a NUL immediately after BOOT.BIN so BOOT.BIN.OLD cannot match.
    addi r7, r5, 8
    ldb  r1, [r7]
    jnz  r1, next_directory_entry

    ; Found it. Save start LBA and byte length before the next disk read
    ; replaces the controller's sector buffer.
    addi r7, r5, 32
    ldw  r10, [r7]            ; BOOT.BIN start LBA
    addi r7, r7, 4
    ldw  r11, [r7]            ; BOOT.BIN byte length
    call build_bootinfo
    jmp  load_boot_file

next_directory_entry:
    addi r5, r5, 64
    subi r6, r6, 1
    subi r9, r9, 1
    jnz  r6, scan_directory_entry

    addi r8, r8, 1
    jmp  scan_directory_sector

load_boot_file:
    ; Empty BOOT.BIN is not bootable.
    jz   r11, boot_not_found

    ; sectors = ceil(byte_length / 512)
    addi r12, r11, 511
    movi r13, 512
    divu r12, r12, r13

    movi r14, 0x00010000      ; destination in guest RAM

load_boot_sector:
    mov  r8, r10
    call disk_read_sector
    jnz  r0, disk_error

    movi r5, 0x90001100       ; MMIO sector source
    movi r6, 512
copy_sector:
    ldb  r1, [r5]
    stb  r1, [r14]
    addi r5, r5, 1
    addi r14, r14, 1
    subi r6, r6, 1
    jnz  r6, copy_sector

    addi r10, r10, 1
    subi r12, r12, 1
    jnz  r12, load_boot_sector

    ; BOOT.BIN is a flat binary assembled for this fixed load address.
    ; Boot ABI v0.2 passes r0 = pointer to the Bootinfo record.
    movi r0, 0x00002000
    jmp  0x00010000

; ---------------------------------------------------------------------------
; build_bootinfo
;   writes the fixed 72-byte Bootinfo v0.2 record at 0x00002000
;   clobbers r0-r3, r5
; ---------------------------------------------------------------------------
build_bootinfo:
    movi r5, 0x00002000

    ; +0x00 magic = "T32B"
    movi r1, 0x42323354
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x04 structure size = 72 bytes
    movi r1, 72
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x08/+0x0c version = 0.2
    movi r1, 0
    stw  r1, [r5]
    addi r5, r5, 4
    movi r1, 2
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x10 flags: bit0 = boot disk valid, bit1 = BIOS services available
    movi r1, 3
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x14 RAM base = 0
    movi r1, 0
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x18 RAM size discovered from platform MMIO.
    movi r2, 0x9000400C
    ldw  r1, [r2]
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x1c boot disk = disk0
    movi r1, 0
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x20 sector size and +0x24 sector count from disk0 MMIO.
    movi r2, 0x90001014
    ldw  r1, [r2]
    stw  r1, [r5]
    addi r5, r5, 4
    addi r2, r2, 4
    ldw  r1, [r2]
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x28 text framebuffer base, +0x2c columns, +0x30 rows.
    movi r1, 0x90000000
    stw  r1, [r5]
    addi r5, r5, 4
    movi r1, 80
    stw  r1, [r5]
    addi r5, r5, 4
    movi r1, 25
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x34 disk MMIO, +0x38 platform MMIO, +0x3c boot entry.
    movi r1, 0x90001000
    stw  r1, [r5]
    addi r5, r5, 4
    movi r1, 0x90004000
    stw  r1, [r5]
    addi r5, r5, 4
    movi r1, 0x00010000
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x40 BIOS service ABI version = 0.1 encoded as 0x00000001.
    movi r1, 1
    stw  r1, [r5]
    addi r5, r5, 4

    ; +0x44 fixed BIOS disk_read service entry.
    movi r1, 0x00001008
    stw  r1, [r5]

    ret

; ---------------------------------------------------------------------------
; disk_read_sector
;   input:  r8 = LBA
;   output: r0 = 0 success, 1 error
;   clobbers r1-r3
; ---------------------------------------------------------------------------
disk_read_sector:
    movi r1, 0x9000100C
    stw  r8, [r1]

    movi r1, 0x90001008
    movi r2, 1
    stw  r2, [r1]

    ; The 0.0.6 controller is synchronous. Validate ERROR after command.
    movi r1, 0x90001010
    ldw  r2, [r1]
    jnz  r2, disk_read_failed

    movi r0, 0
    ret

disk_read_failed:
    movi r0, 1
    ret

; ---------------------------------------------------------------------------
; print_string
;   input: r0 = NUL-terminated string address
;          r4 = display cursor
;   output: r4 advanced past string
;   clobbers r1
; ---------------------------------------------------------------------------
print_string:
    ldb  r1, [r0]
    jz   r1, print_string_done
    stb  r1, [r4]
    addi r0, r0, 1
    addi r4, r4, 1
    jmp  print_string
print_string_done:
    ; Publish the next framebuffer cell as the canonical cross-stage cursor.
    movi r3, 0x00002F00
    stw  r4, [r3]
    ret

; cursor_next_line
;   r4 = current framebuffer cursor
;   advances to column zero of the following row and publishes it.
cursor_next_line:
    movi r1, 0x90000000
    sub  r2, r4, r1
    movi r3, 80
    div  r2, r2, r3
    addi r2, r2, 1
    mul  r2, r2, r3
    add  r4, r1, r2
    movi r3, 0x00002F00
    stw  r4, [r3]
    ret

probe_ext2_disk0:
    ; First try whole-disk EXT2 at base LBA 0.
    movi r1, 0x00002E1C
    movi r2, 0
    stw  r2, [r1]
    movi r8, 2
    call disk_read_sector
    jnz r0, disk_error
    movi r1, 0x90001138
    ldb r2, [r1]
    movi r3, 0x53
    xor r2, r2, r3
    jnz r2, probe_gpt_disk0
    addi r1, r1, 1
    ldb r2, [r1]
    movi r3, 0xEF
    xor r2, r2, r3
    jnz r2, probe_gpt_disk0
    movi r4, 0x900000A0
    movi r0, msg_ext2_disk0
    call print_string
    call cursor_next_line
    jmp ext2_boot_disk0

probe_gpt_disk0:
    ; LBA0 is already known not to be SIMPLE-FLAT. Require a protective MBR.
    movi r8, 0
    call disk_read_sector
    jnz r0, disk_error
    movi r1, 0x900012FE
    ldb r2, [r1]
    movi r3, 0x55
    xor r2, r2, r3
    jnz r2, bad_format
    addi r1, r1, 1
    ldb r2, [r1]
    movi r3, 0xAA
    xor r2, r2, r3
    jnz r2, bad_format
    movi r1, 0x900012C2       ; partition #1 type at MBR offset 450
    ldb r2, [r1]
    movi r3, 0xEE
    xor r2, r2, r3
    jnz r2, bad_format

    ; Validate the primary GPT header signature at LBA1: "EFI PART".
    movi r8, 1
    call disk_read_sector
    jnz r0, disk_error
    movi r1, 0x90001100
    ldw r2, [r1]
    movi r3, 0x20494645       ; "EFI "
    xor r2, r2, r3
    jnz r2, bad_gpt
    addi r1, r1, 4
    ldw r2, [r1]
    movi r3, 0x54524150       ; "PART"
    xor r2, r2, r3
    jnz r2, bad_gpt

    ; Phase 5 accepts the first populated GPT entry. Guppy's fixture places
    ; the Linux filesystem partition in entry #1. Require a 32-bit first LBA.
    movi r8, 2
    call disk_read_sector
    jnz r0, disk_error
    movi r1, 0x90001120       ; entry +32 = first_lba low dword
    ldw r2, [r1]
    jz  r2, bad_gpt
    addi r1, r1, 4
    ldw r3, [r1]
    jnz r3, bad_gpt
    movi r1, 0x00002E1C
    stw r2, [r1]

    ; Confirm EXT2 magic at partition_base + 2 sectors.
    addi r8, r2, 2
    call disk_read_sector
    jnz r0, disk_error
    movi r1, 0x90001138
    ldb r2, [r1]
    movi r3, 0x53
    xor r2, r2, r3
    jnz r2, bad_gpt_ext2
    addi r1, r1, 1
    ldb r2, [r1]
    movi r3, 0xEF
    xor r2, r2, r3
    jnz r2, bad_gpt_ext2
    ; The BIOS banner is sufficient; leave device details to the kernel.
    ; Advance exactly one row, avoiding a blank line between stages.
    movi r4, 0x90000000
    call cursor_next_line
    jmp ext2_boot_disk0

; ---------------------------------------------------------------------------
; EXT2 phase 3 boot loader -- DISK0, Guppy whole-disk EXT2 fixture.
;
; This is deliberately the smallest proven BIOS subset.  It accepts the
; 4096-byte-block / 128-byte-inode filesystem produced by the monitor distro's
; ext2.script, resolves /boot/kernel through directory entries, loads direct
; data blocks at 0x00040000, and transfers control there.
;
; Scratch RAM:
;   0x00002D00 inode image (100 bytes used)
;   0x00002E00 loader state
;   0x00003000 one 4096-byte filesystem block
; ---------------------------------------------------------------------------
ext2_boot_disk0:
    ; We already validated the magic.  Read the superblock again and enforce
    ; the geometry currently exercised by the Guppy regression fixture.
    movi r1, 0x00002E1C
    ldw  r8, [r1]
    addi r8, r8, 2
    call disk_read_sector
    jnz  r0, ext2_fail

    ; s_log_block_size @ +24 must be 2 => 4096-byte blocks.
    movi r1, 0x90001118
    ldw  r2, [r1]
    movi r3, 2
    xor  r2, r2, r3
    jnz  r2, ext2_unsupported

    ; s_inodes_per_group @ +40.
    movi r1, 0x90001128
    ldw  r2, [r1]
    movi r5, 0x00002E08
    stw  r2, [r5]

    ; s_inode_size @ +88 must be 128 for this phase.
    movi r1, 0x90001158
    ldb  r2, [r1]
    addi r1, r1, 1
    ldb  r3, [r1]
    movi r6, 256
    mul  r3, r3, r6
    add  r2, r2, r3
    movi r3, 128
    xor  r6, r2, r3
    jnz  r6, ext2_unsupported

    movi r5, 0x00002E04
    movi r2, 4096
    stw  r2, [r5]
    movi r5, 0x00002E0C
    movi r2, 128
    stw  r2, [r5]
    ; For 4096-byte EXT2, first_data_block=0 and the GDT is block 1.
    movi r5, 0x00002E10
    movi r2, 1
    stw  r2, [r5]

    ; root inode #2 -> find "boot".
    movi r10, 2
    movi r11, 1                  ; target 1 = boot
    call ext2_dir_lookup
    jz   r0, ext2_no_boot_dir
    mov  r10, r0

    ; /boot inode -> find "kernel".
    movi r11, 2                  ; target 2 = kernel
    call ext2_dir_lookup
    jz   r0, ext2_no_kernel
    mov  r10, r0

    ; Load kernel inode fields into 0x2D00.
    call ext2_load_inode
    jnz  r0, ext2_fail

    movi r1, 0x00002D04
    ldw  r12, [r1]               ; remaining byte count
    jz   r12, ext2_fail
    movi r13, 0                  ; direct block index
    movi r1, 0x00002E14
    movi r2, 0x00040000           ; destination (persist across helpers)
    stw  r2, [r1]

ext2_kernel_block_loop:
    jz   r12, ext2_kernel_loaded
    movi r1, 12
    xor  r2, r13, r1
    jz   r2, ext2_kernel_indirect_begin

    movi r1, 0x00002D28          ; inode i_block[0]
    movi r2, 4
    mul  r3, r13, r2
    add  r1, r1, r3
    ldw  r8, [r1]
    jz   r8, ext2_fail
    call ext2_load_block
    jnz  r0, ext2_fail
    call ext2_copy_loaded_kernel_block
    addi r13, r13, 1
    jmp  ext2_kernel_block_loop

; Once the twelve direct blocks are consumed, use i_block[12] as a table
; of 1024 little-endian filesystem block numbers.  The table is reloaded
; for each entry so the same 4 KiB scratch buffer can subsequently hold the
; data block.  It is deliberately simple and bounded rather than clever.
ext2_kernel_indirect_begin:
    movi r13, 0                  ; index within the indirect block
ext2_kernel_indirect_loop:
    jz   r12, ext2_kernel_loaded
    movi r1, 1024
    xor  r2, r13, r1
    jz   r2, ext2_file_too_large

    movi r1, 0x00002D58          ; inode i_block[12]
    ldw  r8, [r1]
    jz   r8, ext2_fail
    call ext2_load_block         ; scratch now contains indirect table
    jnz  r0, ext2_fail

    movi r1, 0x00003000
    movi r2, 4
    mul  r3, r13, r2
    add  r1, r1, r3
    ldw  r8, [r1]
    jz   r8, ext2_fail
    call ext2_load_block         ; scratch now contains file data
    jnz  r0, ext2_fail
    call ext2_copy_loaded_kernel_block
    addi r13, r13, 1
    jmp  ext2_kernel_indirect_loop

; Copy min(4096, remaining file bytes) from scratch to the persistent
; destination pointer.  r12 is the remaining byte count.
ext2_copy_loaded_kernel_block:
    movi r1, 0x00002E14
    ldw  r14, [r1]
    movi r6, 4096
    movi r5, 0x00003000
ext2_copy_kernel_bytes:
    jz   r12, ext2_copy_kernel_done
    jz   r6, ext2_copy_kernel_done
    ldb  r1, [r5]
    stb  r1, [r14]
    addi r5, r5, 1
    addi r14, r14, 1
    subi r6, r6, 1
    subi r12, r12, 1
    jmp  ext2_copy_kernel_bytes
ext2_copy_kernel_done:
    movi r1, 0x00002E14
    stw  r14, [r1]
    ret

ext2_kernel_loaded:
    ; Continue from the canonical cursor instead of guessing a screen row.
    movi r3, 0x00002F00
    ldw  r4, [r3]
    jnz  r4, ext2_kernel_cursor_ready
    movi r4, 0x90000140
ext2_kernel_cursor_ready:
    movi r0, msg_ext2_loaded
    call print_string
    ; Start the kernel on the following line; r4 and shared state now agree.
    call cursor_next_line

    call 0x00040000
    ; Continue after the loaded kernel's libt32 output. The kernel and
    ; libt32 publish the next framebuffer cell through the shared cursor.
    movi r3, 0x00002F00
    ldw  r4, [r3]
    movi r0, msg_ext2_returned
    call print_string
    halt

; ext2_load_block
;   r8 = filesystem block number; loads 4096 bytes at 0x3000.
;   returns r0 = 0/1.
ext2_load_block:
    movi r1, 8
    mul  r8, r8, r1              ; 4096 / 512 = 8 sectors
    movi r1, 0x00002E1C
    ldw  r2, [r1]
    add  r8, r8, r2              ; filesystem-relative -> disk LBA
    movi r14, 0x00003000
    movi r7, 8
ext2_load_block_sector:
    call disk_read_sector
    jnz  r0, ext2_load_block_fail
    movi r5, 0x90001100
    movi r6, 512
ext2_load_block_copy:
    ldb  r1, [r5]
    stb  r1, [r14]
    addi r5, r5, 1
    addi r14, r14, 1
    subi r6, r6, 1
    jnz  r6, ext2_load_block_copy
    addi r8, r8, 1
    subi r7, r7, 1
    jnz  r7, ext2_load_block_sector
    movi r0, 0
    ret
ext2_load_block_fail:
    movi r0, 1
    ret

; ext2_load_inode
;   r10 = inode number; copies first 100 bytes to 0x2D00.
;   returns r0 = 0/1.
ext2_load_inode:
    ; inode numbers are 1-based. Reject inode 0 before doing arithmetic.
    jz   r10, ext2_inode_fail

    ; group = (inode - 1) / inodes_per_group
    ; local = (inode - 1) - group * inodes_per_group
    subi r5, r10, 1
    movi r1, 0x00002E08
    ldw  r6, [r1]
    jz   r6, ext2_inode_fail
    divu r9, r5, r6
    mul  r7, r9, r6
    sub  r5, r5, r7              ; r5 = local inode index
    movi r1, 0x00002E18
    stw  r5, [r1]                ; helpers clobber r5

    ; Locate the 32-byte group descriptor. With 4 KiB blocks there are
    ; 128 descriptors per GDT block, so this also handles inode groups
    ; beyond group zero without special cases.
    movi r6, 32
    mul  r7, r9, r6              ; byte offset in GDT
    movi r6, 4096
    divu r8, r7, r6              ; GDT block delta
    mul  r3, r8, r6
    sub  r7, r7, r3              ; descriptor offset in block
    addi r8, r8, 1               ; first GDT block is filesystem block 1
    call ext2_load_block
    jnz  r0, ext2_inode_fail
    ; ext2_load_block clobbers r7, so recompute descriptor offset from group.
    movi r6, 32
    mul  r7, r9, r6
    movi r6, 4096
    divu r3, r7, r6
    mul  r3, r3, r6
    sub  r7, r7, r3
    movi r1, 0x00003000
    add  r1, r1, r7
    addi r1, r1, 8               ; bg_inode_table
    ldw  r4, [r1]
    jz   r4, ext2_inode_fail

    ; inode byte offset = inode_table * block_size + local * inode_size.
    movi r6, 4096
    mul  r4, r4, r6
    movi r1, 0x00002E0C
    ldw  r6, [r1]
    movi r1, 0x00002E18
    ldw  r5, [r1]
    mul  r5, r5, r6
    add  r5, r5, r4
    movi r6, 512
    divu r8, r5, r6
    mul  r7, r8, r6
    sub  r7, r5, r7
    movi r1, 0x00002E1C
    ldw  r2, [r1]
    add  r8, r8, r2              ; filesystem-relative -> disk LBA

    ; We copy only the fields through i_block[14] (100 bytes). The supported
    ; inode sizes are >=128 and the standard alignment means this slice does
    ; not cross a 512-byte sector for the currently supported geometry.
    call disk_read_sector
    jnz  r0, ext2_inode_fail
    movi r5, 0x90001100
    add  r5, r5, r7
    movi r14, 0x00002D00
    movi r6, 100
ext2_inode_copy:
    ldb  r1, [r5]
    stb  r1, [r14]
    addi r5, r5, 1
    addi r14, r14, 1
    subi r6, r6, 1
    jnz  r6, ext2_inode_copy
    movi r0, 0
    ret
ext2_inode_fail:
    movi r0, 1
    ret

; ext2_dir_lookup
;   r10 = directory inode, r11 = target (1 "boot", 2 "kernel")
;   returns r0 = inode or 0.  Phase 3 scans direct blocks only.
ext2_dir_lookup:
    call ext2_load_inode
    jnz  r0, ext2_dir_not_found
    movi r9, 0                   ; direct block index
ext2_dir_next_block:
    movi r1, 12
    xor  r2, r9, r1
    jz   r2, ext2_dir_not_found
    movi r1, 0x00002D28
    movi r2, 4
    mul  r3, r9, r2
    add  r1, r1, r3
    ldw  r8, [r1]
    jz   r8, ext2_dir_not_found
    call ext2_load_block
    jnz  r0, ext2_dir_not_found
    movi r5, 0                   ; offset within 4096-byte directory block
ext2_dir_entry:
    movi r1, 4096
    xor  r2, r5, r1
    jz   r2, ext2_dir_advance_block
    movi r6, 0x00003000
    add  r6, r6, r5
    ldw  r7, [r6]                ; inode
    addi r1, r6, 4
    ldb  r2, [r1]                ; rec_len low
    addi r1, r1, 1
    ldb  r3, [r1]                ; rec_len high
    movi r4, 256
    mul  r3, r3, r4
    add  r3, r3, r2              ; r3 = rec_len
    ; rec_len must be >=8, 4-byte aligned, and stay within this block.
    jz   r3, ext2_dir_not_found
    movi r1, 4
    divu r4, r3, r1
    mul  r4, r4, r1
    xor  r4, r4, r3
    jnz  r4, ext2_dir_not_found
    movi r1, 8
    divu r4, r3, r1              ; zero only for rec_len < 8
    jz   r4, ext2_dir_not_found
    movi r1, 4096
    sub  r4, r1, r5              ; bytes remaining in this block
    subi r2, r3, 1
    divu r2, r2, r4              ; nonzero iff rec_len > remaining
    jnz  r2, ext2_dir_not_found
    jz   r7, ext2_dir_skip
    addi r1, r6, 6
    ldb  r2, [r1]                ; name_len
    ; name_len must fit inside rec_len - 8.
    addi r4, r2, 8
    ; Compare by division: if (name_len+8) > rec_len, quotient of
    ; (name_len+8-1)/rec_len is nonzero. rec_len is never zero here.
    subi r4, r4, 1
    divu r4, r4, r3
    jnz  r4, ext2_dir_not_found
    movi r1, 1
    xor  r4, r11, r1
    jz   r4, ext2_match_boot
    jmp  ext2_match_kernel
ext2_match_boot:
    movi r1, 4
    xor  r4, r2, r1
    jnz  r4, ext2_dir_skip
    addi r1, r6, 8
    ldw  r4, [r1]
    movi r1, 0x746F6F62          ; "boot"
    xor  r4, r4, r1
    jz   r4, ext2_dir_found
    jmp  ext2_dir_skip
ext2_match_kernel:
    movi r1, 6
    xor  r4, r2, r1
    jnz  r4, ext2_dir_skip
    addi r1, r6, 8
    ldw  r4, [r1]
    movi r1, 0x6E72656B          ; "kern"
    xor  r4, r4, r1
    jnz  r4, ext2_dir_skip
    addi r1, r6, 12
    ldb  r4, [r1]
    movi r1, 0x65                ; 'e'
    xor  r4, r4, r1
    jnz  r4, ext2_dir_skip
    addi r1, r6, 13
    ldb  r4, [r1]
    movi r1, 0x6C                ; 'l'
    xor  r4, r4, r1
    jz   r4, ext2_dir_found
ext2_dir_skip:
    add  r5, r5, r3
    jmp  ext2_dir_entry
ext2_dir_advance_block:
    addi r9, r9, 1
    jmp  ext2_dir_next_block
ext2_dir_found:
    mov  r0, r7
    ret
ext2_dir_not_found:
    movi r0, 0
    ret

ext2_no_boot_dir:
    movi r4, 0x90000140
    movi r0, msg_ext2_no_boot
    call print_string
    halt
ext2_no_kernel:
    movi r4, 0x90000140
    movi r0, msg_ext2_no_kernel
    call print_string
    halt
ext2_file_too_large:
    movi r4, 0x90000140
    movi r0, msg_ext2_too_large
    call print_string
    halt
ext2_unsupported:
    movi r4, 0x90000140
    movi r0, msg_ext2_unsupported
    call print_string
    halt
ext2_fail:
    movi r4, 0x90000140
    movi r0, msg_ext2_fail
    call print_string
    halt

no_disk:
    ; DISK0 is absent.  Probe DISK1 so BIOS device discovery already has a
    ; useful second-device path before EXT2 loading is added.
    movi r1, 0x9000101C
    movi r2, 1
    stw r2, [r1]
    movi r1, 0x90001004
    ldw r2, [r1]
    movi r3, 1
    and r2, r2, r3
    jz r2, no_disks

    movi r8, 0
    call disk_read_sector
    jnz r0, disk_error
    movi r1, 0x90001100
    ldw r2, [r1]
    movi r3, 0x544C4653
    xor r2, r2, r3
    jz r2, disk1_sflat

    movi r8, 2
    call disk_read_sector
    jnz r0, disk_error
    movi r1, 0x90001138
    ldb r2, [r1]
    movi r3, 0x53
    xor r2, r2, r3
    jnz r2, disk1_unknown
    addi r1, r1, 1
    ldb r2, [r1]
    movi r3, 0xEF
    xor r2, r2, r3
    jnz r2, disk1_unknown
    movi r4, 0x900000A0
    movi r0, msg_ext2_disk1
    call print_string
    halt

disk1_sflat:
    movi r4, 0x900000A0
    movi r0, msg_sflat_disk1
    call print_string
    halt

disk1_unknown:
    movi r4, 0x900000A0
    movi r0, msg_unknown_disk1
    call print_string
    halt

bad_gpt:
    movi r4, 0x900000A0
    movi r0, msg_bad_gpt
    call print_string
    halt

bad_gpt_ext2:
    movi r4, 0x900000A0
    movi r0, msg_bad_gpt_ext2
    call print_string
    halt

no_disks:
    movi r1, 0x9000101C
    movi r2, 0
    stw r2, [r1]
    movi r4, 0x900000A0
    movi r0, msg_no_disk
    call print_string
    halt

bad_format:
    movi r4, 0x900000A0
    movi r0, msg_bad_format
    call print_string
    halt

boot_not_found:
    movi r4, 0x900000A0
    movi r0, msg_no_boot
    call print_string
    halt

disk_error:
    movi r4, 0x900000A0
    movi r0, msg_disk_error
    call print_string
    halt

msg_banner:
    .ascii "T32 BIOS 0.0.12"
    .byte 0
msg_ext2_loaded:
    .ascii "EXT2 /boot/kernel loaded - jumping"
    .byte 0
msg_ext2_returned:
    .ascii "EXT2 kernel returned to BIOS"
    .byte 0
msg_ext2_no_boot:
    .ascii "EXT2 /boot not found"
    .byte 0
msg_ext2_no_kernel:
    .ascii "EXT2 /boot/kernel not found"
    .byte 0
msg_ext2_too_large:
    .ascii "EXT2 kernel exceeds single-indirect limit"
    .byte 0
msg_ext2_unsupported:
    .ascii "EXT2 geometry unsupported"
    .byte 0
msg_ext2_fail:
    .ascii "EXT2 boot failed"
    .byte 0
msg_no_disk:
    .ascii "No boot disk present"
    .byte 0
msg_ext2_disk0:
    .ascii "DISK0 EXT2 detected"
    .byte 0
msg_ext2_disk1:
    .ascii "DISK1 EXT2 detected - loader pending"
    .byte 0
msg_sflat_disk1:
    .ascii "DISK1 SIMPLE-FLAT detected - selection pending"
    .byte 0
msg_unknown_disk1:
    .ascii "DISK1 present - unknown format"
    .byte 0
msg_gpt_ext2_disk0:
    .ascii "TDA T3D1 0x90001000"
    .ascii " GPT EXT2 detected"
    .byte 0
msg_bad_gpt:
    .ascii "DISK0 GPT invalid or unsupported"
    .byte 0
msg_bad_gpt_ext2:
    .ascii "DISK0 GPT partition is not EXT2"
    .byte 0
msg_bad_format:
    .ascii "Disk0 not SIMPLE-FLAT v0.1"
    .byte 0
msg_no_boot:
    .ascii "BOOT.BIN not found"
    .byte 0
msg_disk_error:
    .ascii "Disk0 read error"
    .byte 0

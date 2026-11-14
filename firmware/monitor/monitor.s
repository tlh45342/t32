; T32 MONITOR 0.0.5 startup
;
; Stage-3 ABI v0.1:
;   load/entry address 0x00020000
;   r0 = pointer to Bootinfo v0.2
;   all other general-purpose registers unspecified
;
; This shim establishes the C execution environment, validates the handoff,
; calls compiler-generated main(), verifies its r0 return value, and reports
; success on the text console.
;
; It deliberately keeps machine-specific setup outside C for this first
; mixed-language milestone.

.section .text
.global _start
.extern main

_start:
    ; Stage 3 owns its stack; never inherit BOOT's stack state.
    movi r15, 0x0000E000
    mov  r8, r0

    ; Validate Bootinfo magic "T32B".
    ldw  r1, [r8]
    movi r2, 0x42323354
    xor  r1, r1, r2
    jnz  r1, bad_handoff

    ; Bootinfo v0.2 is 72 bytes.
    addi r3, r8, 4
    ldw  r1, [r3]
    movi r2, 72
    xor  r1, r1, r2
    jnz  r1, bad_handoff

    ; Validate version 0.2.
    addi r3, r3, 4
    ldw  r1, [r3]
    jnz  r1, bad_handoff
    addi r3, r3, 4
    ldw  r1, [r3]
    movi r2, 2
    xor  r1, r1, r2
    jnz  r1, bad_handoff

    ; The existing t32-cc ABI returns int values in r0.
    call main
    mov  r9, r0

    movi r1, 42
    xor  r1, r9, r1
    jnz  r1, bad_c_return

    ; Once C main() starts the interactive monitor it owns the console.
    ; Do not paint fixed framebuffer rows after main returns; scrolling may
    ; have moved or reused those rows.
    mov  r0, r9
    halt

bad_handoff:
    movi r4, 0x90000320
    movi r0, msg_bad_handoff
    call print_string
    movi r0, 1
    halt

bad_c_return:
    movi r4, 0x90000460
    movi r0, msg_bad_return
    call print_string
    mov  r0, r9
    halt


.global t32_rtc_epoch
t32_rtc_epoch:
    movi r2, 0x90003008
    ldw  r0, [r2]
    ret

.global t32_getchar
t32_getchar:
    movi r2, 0x90002004
t32_getchar_wait:
    ldw  r1, [r2]
    movi r3, 1
    and  r1, r1, r3
    jz   r1, t32_getchar_wait
    movi r2, 0x90002008
    ldw  r0, [r2]
    ret

; ---------------------------------------------------------------------------
; t32_run_file -- primitive generic Stage3 flat-binary loader v0.2
;
; r0 points to a zero-terminated SIMPLE-FLAT filename.  The file is loaded into the
; fixed application slot at 0x00040000 and CALLed.  Applications are still
; linked for that same fixed address: there is no relocation or image header.
;
; Return r0: application return value, 1 disk read error, 2 file not found,
;            3 invalid SIMPLE-FLAT directory contract.
; Preserves r8-r14 for the C ABI.
.global t32_run_file
t32_run_file:
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    addi r14, r0, 4            ; requested filename after "run "

    ; Read and validate SIMPLE-FLAT header in scratch RAM.
    movi r0, 0
    movi r1, 0
    movi r2, 0x00003000
    call 0x00001008
    jnz  r0, run_finish
    movi r3, 0x00003000
    ldw  r1, [r3]
    movi r2, 0x544C4653
    xor  r1, r1, r2
    jnz  r1, run_bad_format

    movi r3, 0x00003010
    ldw  r10, [r3]             ; directory LBA
    addi r3, r3, 4
    ldw  r9, [r3]              ; directory entry count
    movi r2, 32
    xor  r1, r9, r2
    jnz  r1, run_bad_format
    addi r3, r3, 4
    ldw  r1, [r3]              ; directory entry size
    movi r2, 64
    xor  r1, r1, r2
    jnz  r1, run_bad_format

run_scan_sector:
    jz   r9, run_not_found
    movi r0, 0
    mov  r1, r10
    movi r2, 0x00003000
    call 0x00001008
    jnz  r0, run_finish
    movi r5, 0x00003000
    movi r6, 8

run_scan_entry:
    jz   r9, run_not_found
    movi r7, 0

run_compare_name:
    add  r3, r14, r7
    ldb  r1, [r3]
    add  r3, r5, r7
    ldb  r2, [r3]
    xor  r3, r1, r2
    jz   r3, run_name_equal
    ; ASCII case-insensitive fallback: toggle bit 0x20 in the requested byte.
    movi r4, 0x20
    xor  r4, r1, r4
    xor  r3, r4, r2
    jnz  r3, run_next_entry
run_name_equal:
    jz   r1, run_found
    addi r7, r7, 1
    movi r3, 32
    xor  r3, r7, r3
    jz   r3, run_next_entry
    jmp  run_compare_name

run_found:
    addi r3, r5, 32
    ldw  r11, [r3]             ; file start LBA
    addi r3, r3, 4
    ldw  r12, [r3]             ; byte length
    jz   r12, run_not_found
    addi r12, r12, 511
    movi r13, 512
    divu r12, r12, r13         ; sector count
    movi r13, 0x00040000

run_load_sector:
    movi r0, 0
    mov  r1, r11
    mov  r2, r13
    call 0x00001008
    jnz  r0, run_finish
    addi r11, r11, 1
    addi r13, r13, 512
    subi r12, r12, 1
    jnz  r12, run_load_sector

    ; CALL gives the flat application a normal return path to Stage3.
    call 0x00040000
    jmp run_finish

run_next_entry:
    addi r5, r5, 64
    subi r6, r6, 1
    subi r9, r9, 1
    jnz  r6, run_scan_entry
    addi r10, r10, 1
    jmp  run_scan_sector

run_not_found:
    movi r0, 2
    jmp run_finish

run_bad_format:
    movi r0, 3

run_finish:
    pop  r14
    pop  r13
    pop  r12
    pop  r11
    pop  r10
    pop  r9
    pop  r8
    ret

; ---------------------------------------------------------------------------
; t32_disk_list -- print the names in the SIMPLE-FLAT directory.
;
; Return r0: 0 success, 1 disk read error, 3 invalid SIMPLE-FLAT directory contract.
; Preserves r8-r14 for the C ABI.
.global t32_disk_list
.extern putchar
t32_disk_list:
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14

    movi r0, 0
    movi r1, 0
    movi r2, 0x00003000
    call 0x00001008
    jnz  r0, list_finish
    movi r3, 0x00003000
    ldw  r1, [r3]
    movi r2, 0x544C4653
    xor  r1, r1, r2
    jnz  r1, list_bad_format

    movi r3, 0x00003010
    ldw  r10, [r3]             ; directory LBA
    addi r3, r3, 4
    ldw  r9, [r3]              ; directory entry count
    movi r2, 32
    xor  r1, r9, r2
    jnz  r1, list_bad_format
    addi r3, r3, 4
    ldw  r1, [r3]              ; directory entry size
    movi r2, 64
    xor  r1, r1, r2
    jnz  r1, list_bad_format

list_sector:
    jz   r9, list_success
    movi r0, 0
    mov  r1, r10
    movi r2, 0x00003000
    call 0x00001008
    jnz  r0, list_finish
    movi r11, 0x00003000
    movi r12, 8

list_entry:
    jz   r9, list_success
    ldb  r1, [r11]
    jz   r1, list_next_entry
    movi r13, 0

list_name:
    add  r3, r11, r13
    ldb  r0, [r3]
    jz   r0, list_newline
    call putchar
    addi r13, r13, 1
    movi r3, 32
    xor  r3, r13, r3
    jnz  r3, list_name

list_newline:
    movi r0, 10
    call putchar

list_next_entry:
    addi r11, r11, 64
    subi r12, r12, 1
    subi r9, r9, 1
    jnz  r12, list_entry
    addi r10, r10, 1
    jmp  list_sector

list_success:
    movi r0, 0
    jmp list_finish

list_bad_format:
    movi r0, 3

list_finish:
    pop  r14
    pop  r13
    pop  r12
    pop  r11
    pop  r10
    pop  r9
    pop  r8
    ret

print_string:
    ldb  r1, [r0]
    jz   r1, print_string_done
    stb  r1, [r4]
    addi r0, r0, 1
    addi r4, r4, 1
    jmp  print_string
print_string_done:
    ret

msg_bad_handoff:
    .ascii "C STAGE3 HANDOFF INVALID"
    .byte 0
msg_bad_return:
    .ascii "C main() RETURN FAILED"
    .byte 0

; ---------------------------------------------------------------------------
; Raw multi-disk diagnostic helpers.  Device 0 is restored before returning
; so existing BIOS disk services continue to see the boot disk.
.global t32_disk_present_raw
t32_disk_present_raw:
    movi r3, 0x9000101C
    stw  r0, [r3]
    movi r3, 0x90001004
    ldw  r0, [r3]
    movi r1, 1
    and  r0, r0, r1
    movi r3, 0x9000101C
    movi r1, 0
    stw  r1, [r3]
    ret

.global t32_disk_sector_count_raw
t32_disk_sector_count_raw:
    movi r3, 0x9000101C
    stw  r0, [r3]
    movi r3, 0x90001018
    ldw  r0, [r3]
    movi r3, 0x9000101C
    movi r1, 0
    stw  r1, [r3]
    ret

; int t32_disk_read_raw(device, lba, destination)
.global t32_disk_read_raw
t32_disk_read_raw:
    push r8
    push r9
    movi r3, 0x9000101C
    stw  r0, [r3]
    movi r3, 0x9000100C
    stw  r1, [r3]
    movi r3, 0x90001008
    movi r4, 1
    stw  r4, [r3]
    movi r3, 0x90001010
    ldw  r0, [r3]
    jnz  r0, disk_raw_restore
    movi r8, 0x90001100
    mov  r9, r2
    movi r4, 512
disk_raw_copy:
    ldb  r3, [r8]
    stb  r3, [r9]
    addi r8, r8, 1
    addi r9, r9, 1
    subi r4, r4, 1
    jnz  r4, disk_raw_copy
    movi r0, 0
disk_raw_restore:
    mov  r9, r0
    movi r3, 0x9000101C
    movi r4, 0
    stw  r4, [r3]
    mov  r0, r9
    pop  r9
    pop  r8
    ret
.global t32_disk_buffer_byte_raw
t32_disk_buffer_byte_raw:
    movi r1, 0x00003000
    add  r1, r1, r0
    ldb  r0, [r1]
    ret

; int t32_ram_byte_raw(address)
; Read one byte from guest RAM. Used by the read-only EXT2 probe after raw
; sectors have been copied into its 4 KiB scratch buffer at 0x00003000.
.global t32_ram_byte_raw
t32_ram_byte_raw:
    ldb r0, [r0]
    ret

.global t32_ram_word_raw
t32_ram_word_raw:
    ldw r0, [r0]
    ret

.global t32_ram_word_write_raw
t32_ram_word_write_raw:
    stw r1, [r0]
    movi r0, 0
    ret


; Phase 2 EXT2 loader helpers.
.global t32_ram_byte_write_raw
t32_ram_byte_write_raw:
    stb r1, [r0]
    movi r0, 0
    ret

.global t32_call_40000
t32_call_40000:
    call 0x00040000
    ret

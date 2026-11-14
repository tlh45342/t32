; firmware/bios/bios.asm
; x86 shim BIOS 0.0.12
;
; Phase-4 contract:
;   - reset begins at FFFF:0000 (physical FFFF0)
;   - reset vector enters F000:0000
;   - BIOS installs INT 10h, INT 12h, INT 13h and INT 16h vectors in the IVT
;   - BIOS boot tries floppy A: first through public INT 13h
;   - if floppy is absent/non-bootable, BIOS probes primary ATA master
;   - ATA HDD LBA0 is read with legacy PIO and booted as DL=80h
;   - BOOT and STAGE2 print through public INT 10h AH=0Eh
;   - BOOT reads stage2 through public INT 13h AH=02h
;
; INT F1h remains a private firmware/VM bridge.  INT 10h and INT 13h are
; guest-facing compatibility boundaries.

cpu 8086
bits 16
org 0

bios_entry:
    ; Install INT 10h vector at IVT entry 10h (physical 0000:0040).
    mov ax, 0x0000
    mov es, ax
    mov di, 0x0040
    mov ax, int10_handler
    mov [es:di+0], ax
    mov ax, 0xF000
    mov [es:di+2], ax

    ; Install INT 12h vector at IVT entry 12h (physical 0000:0048).
    ; IBM-PC-compatible conventional-memory service.
    mov di, 0x0048
    mov ax, int12_handler
    mov [es:di+0], ax
    mov ax, 0xF000
    mov [es:di+2], ax

    ; Install INT 13h vector at IVT entry 13h (physical 0000:004C).
    mov di, 0x004C
    mov ax, int13_handler
    mov [es:di+0], ax
    mov ax, 0xF000
    mov [es:di+2], ax


    ; Install INT 16h vector at IVT entry 16h (physical 0000:0058).
    mov di, 0x0058
    mov ax, int16_handler
    mov [es:di+0], ax
    mov ax, 0xF000
    mov [es:di+2], ax

    ; Banner: row 0, still direct VGA so BIOS service testing remains
    ; independent of BIOS self-hosting.
    mov ax, 0xB800
    mov es, ax
    mov di, 0

    mov ax, 0x0778            ; x
    mov [es:di+0], ax
    mov ax, 0x0738            ; 8
    mov [es:di+2], ax
    mov ax, 0x0736            ; 6
    mov [es:di+4], ax
    mov ax, 0x0720            ; space
    mov [es:di+6], ax
    mov ax, 0x0742            ; B
    mov [es:di+8], ax
    mov ax, 0x0749            ; I
    mov [es:di+10], ax
    mov ax, 0x074F            ; O
    mov [es:di+12], ax
    mov ax, 0x0753            ; S
    mov [es:di+14], ax
    mov ax, 0x0720            ; space
    mov [es:di+16], ax
    mov ax, 0x0730            ; 0
    mov [es:di+18], ax
    mov ax, 0x072E            ; .
    mov [es:di+20], ax
    mov ax, 0x0730            ; 0
    mov [es:di+22], ax
    mov ax, 0x072E            ; .
    mov [es:di+24], ax
    mov ax, 0x0731            ; 1
    mov [es:di+26], ax
    mov ax, 0x0732            ; 2
    mov [es:di+28], ax

    ; ------------------------------------------------------------------
    ; Compiled-in boot policy, phase 30:
    ;   1. floppy A:
    ;   2. primary ATA master (IDE0:M)
    ;
    ; Secondary channel/slave and ATAPI discovery are intentionally left
    ; for the phase that adds those guest-visible devices.  Do not report
    ; hardware the VM does not yet emulate.
    ; ------------------------------------------------------------------

    ; Try floppy A: through the public BIOS INT 13h boundary.
    xor ax, ax
    mov es, ax
    mov bx, 0x7C00
    mov cx, 0x0001            ; CH=0 cylinder, CL=1 sector
    mov dx, 0x0000            ; DH=0 head, DL=0 drive A:
    mov ax, 0x0201            ; AH=02 read, AL=1 sector
    int 0x13
    jc try_ide0_master

    ; A successful read is only a boot candidate if it has 55 AA.
    mov ax, [es:0x7DFE]
    cmp ax, 0xAA55
    jne try_ide0_master

    mov dx, 0x0000            ; boot drive DL=00h
    jmp 0x0000:0x7C00

try_ide0_master:
    ; Primary ATA master, legacy task-file ports.
    mov dx, 0x1F6
    mov al, 0xE0              ; master + LBA mode + high LBA nibble 0
    out dx, al

    ; ATA settling delay: four alternate-status reads.
    mov dx, 0x3F6
    in al, dx
    in al, dx
    in al, dx
    in al, dx

    ; A zero status is the VM's clean "no ATA device" result.
    mov dx, 0x1F7
    in al, dx
    or al, al
    jz no_boot_device

    ; Program READ SECTORS (20h), one sector at LBA 0.
    mov dx, 0x1F2
    mov al, 1
    out dx, al
    mov dx, 0x1F3
    xor al, al
    out dx, al
    mov dx, 0x1F4
    out dx, al
    mov dx, 0x1F5
    out dx, al
    mov dx, 0x1F6
    mov al, 0xE0
    out dx, al
    mov dx, 0x1F7
    mov al, 0x20
    out dx, al

    ; Poll until BSY clears and DRQ appears.  ERR aborts immediately.
    mov cx, 0xFFFF
.ide_wait:
    in al, dx
    test al, 0x01             ; ERR
    jnz no_boot_device
    test al, 0x80             ; BSY
    jnz .ide_next
    test al, 0x08             ; DRQ
    jnz .ide_read
.ide_next:
    dec cx
    jnz .ide_wait
    jmp no_boot_device

.ide_read:
    xor ax, ax
    mov es, ax
    mov di, 0x7C00
    mov dx, 0x1F0
    mov cx, 256
.ide_word:
    in ax, dx
    stosw
    dec cx
    jnz .ide_word

    ; Require the conventional PC boot-sector signature.
    mov ax, [es:0x7DFE]
    cmp ax, 0xAA55
    jne no_boot_device

    mov dx, 0x0080            ; boot drive DL=80h
    jmp 0x0000:0x7C00

no_boot_device:
    ; Keep failure unmistakable.  Use INT 10h now that the vector is live.
    ; DS is not guaranteed after probing boot media; point it at BIOS ROM.
    push cs
    pop ds
    mov si, msg_no_boot
.print_no_boot:
    lodsb
    or al, al
    jz .halt
    mov ah, 0x0E
    int 0x10
    jmp .print_no_boot
.halt:
    hlt
    jmp .halt

msg_no_boot: db 13,10,"NO BOOT DEVICE",13,10,0

; ---------------------------------------------------------------------------
; INT 10h - phase-4 teletype shim
;
; Supported guest contract:
;   AH=0Eh
;   AL=character
;
; The private bridge owns the temporary VGA cursor and performs the character
; write.  This keeps INT 10h as a real IVT/IRET BIOS boundary while postponing
; full CRTC/VGA device emulation.
; ---------------------------------------------------------------------------
int10_handler:
    int 0xF1
    iret

; ---------------------------------------------------------------------------
; INT 12h - conventional memory size
;
; IBM PC BIOS contract:
;   AX = conventional memory size in KiB.
;
; This machine currently exposes the classic 640 KiB boundary.
; ---------------------------------------------------------------------------
int12_handler:
    mov ax, 0x0280
    iret

; ---------------------------------------------------------------------------
; INT 13h - PC-compatible floppy shim
;
; Supported guest contract:
;   AH=00h              reset disk system
;   AH=02h              read sectors
;   AL=count            sectors to read
;   CH=cylinder low 8
;   CL[5:0]=sector      1-based
;   CL[7:6]=cylinder high bits
;   DH=head
;   DL=drive            0 = A:
;   ES:BX=destination
;
; The private F1h bridge decodes CHS, maps it onto the VM's LBA-backed floppy,
; and patches the saved FLAGS image so IRET returns the BIOS CF result to the
; caller.
; ---------------------------------------------------------------------------
int13_handler:
    ; HDD requests are handled in BIOS firmware.  Floppy requests still use
    ; the private bridge while the floppy device remains VM-backed.
    cmp dl, 0x80
    jae .hdd_dispatch
    jmp .private_bridge

.hdd_dispatch:
    ; Phase 32 contract:
    ;   drive 80h, AH=00h reset
    ;   drive 80h, AH=02h read 1..63 sectors on cylinder 0/head 0
    ;   drive 80h, AH=42h EDD packet read using ATA-28
    ;
    ; This remains deliberately CHS-small, but AL is now honored as a real
    ; multi-sector count and is passed directly to ATA READ SECTORS.
    cmp dl, 0x80
    je .hdd_drive_ok
    jmp .hdd_error
.hdd_drive_ok:
    cmp ah, 0x00
    jne .hdd_not_reset
    jmp .hdd_reset
.hdd_not_reset:
    cmp ah, 0x02
    jne .hdd_not_chs_read
    jmp .hdd_read_fn
.hdd_not_chs_read:
    cmp ah, 0x42
    jne .hdd_bad_function
    jmp .hdd_ext_read_fn
.hdd_bad_function:
    jmp .hdd_error

.hdd_ext_read_fn:
    ; EDD extended read (AH=42h), drive 80h.  DS:SI points at a
    ; 16-byte Disk Address Packet.  This is the loader-facing path used
    ; once Blackjack must read beyond the deliberately tiny CHS window.
    cmp byte [si], 0x10
    je .hdd_ext_dap_ok
    jmp .hdd_error
.hdd_ext_dap_ok:
    mov ax, [si+2]             ; sector count (word in DAP)
    or al, al
    jnz .hdd_ext_count_nonzero
    jmp .hdd_error
.hdd_ext_count_nonzero:
    or ah, ah
    jz .hdd_ext_count_ok
    jmp .hdd_error             ; this BIOS accepts 1..255 sectors/call
.hdd_ext_count_ok:
    mov bl, al

    ; Destination comes from DAP segment:offset.
    mov di, [si+4]
    mov ax, [si+6]
    mov es, ax

    ; ATA-28 supports the low 28 bits of the DAP LBA.  Blackjack's
    ; development disks are tiny, but reject a nonzero upper dword rather
    ; than silently truncating it.
    mov ax, [si+12]
    or ax, [si+14]
    jz .hdd_ext_upper_ok
    jmp .hdd_error
.hdd_ext_upper_ok:
    mov al, [si+11]
    and al, 0xF0
    jz .hdd_ext_lba28_ok
    jmp .hdd_error
.hdd_ext_lba28_ok:

    mov dx, 0x1F6
    mov al, [si+11]
    and al, 0x0F
    or al, 0xE0
    out dx, al
    mov dx, 0x3F6
    in al, dx
    in al, dx
    in al, dx
    in al, dx

    mov dx, 0x1F2
    mov al, bl
    out dx, al
    mov dx, 0x1F3
    mov al, [si+8]
    out dx, al
    mov dx, 0x1F4
    mov al, [si+9]
    out dx, al
    mov dx, 0x1F5
    mov al, [si+10]
    out dx, al
    mov dx, 0x1F7
    mov al, 0x20
    out dx, al

    mov cx, 0xFFFF
.hdd_ext_wait:
    in al, dx
    test al, 0x01
    jz .hdd_ext_no_err
    jmp .hdd_error
.hdd_ext_no_err:
    test al, 0x80
    jnz .hdd_ext_next
    test al, 0x08
    jnz .hdd_ext_read
.hdd_ext_next:
    dec cx
    jnz .hdd_ext_wait
    jmp .hdd_error

.hdd_ext_read:
    mov dx, 0x1F0
    xor cx, cx
    mov ch, bl                 ; count * 256 words
.hdd_ext_word:
    in ax, dx
    stosw
    dec cx
    jnz .hdd_ext_word

    xor ah, ah
    mov al, bl
    push bp
    mov bp, sp
    and word [ss:bp+6], 0xFFFE
    pop bp
    iret

.hdd_read_fn:
    ; AL=count.  Zero is not accepted by this BIOS service even though ATA
    ; itself defines sector-count zero as 256 sectors.
    or al, al
    jnz .hdd_count_nonzero
    jmp .hdd_error
.hdd_count_nonzero:
    mov di, bx                 ; ES:DI is the transfer destination
    mov bl, al                 ; BL keeps the requested sector count

    cmp ch, 0x00
    je .hdd_cyl_ok
    jmp .hdd_error
.hdd_cyl_ok:
    cmp dh, 0x00
    je .hdd_head_ok
    jmp .hdd_error
.hdd_head_ok:
    mov al, cl
    and al, 0x3F
    cmp al, 1
    jae .hdd_sector_low_ok
    jmp .hdd_error
.hdd_sector_low_ok:
    cmp al, 63
    jbe .hdd_sector_high_ok
    jmp .hdd_error
.hdd_sector_high_ok:
    ; This phase does not cross a 63-sector CHS track boundary.
    mov bh, al                 ; BH = starting CHS sector (1-based)
    add al, bl
    dec al                     ; last sector = start + count - 1
    cmp al, 63
    jbe .hdd_range_ok
    jmp .hdd_error
.hdd_range_ok:
    mov al, bh
    dec al                     ; sector 1 -> LBA0
    push ax                    ; preserve low LBA byte while selecting drive

    mov dx, 0x1F6
    mov al, 0xE0               ; IDE0 master, LBA mode
    out dx, al
    mov dx, 0x3F6
    in al, dx
    in al, dx
    in al, dx
    in al, dx

    mov dx, 0x1F2
    mov al, bl                 ; ATA sector count
    out dx, al
    mov dx, 0x1F3
    pop ax                     ; starting low LBA
    out dx, al
    mov dx, 0x1F4
    xor al, al
    out dx, al
    mov dx, 0x1F5
    out dx, al
    mov dx, 0x1F6
    mov al, 0xE0
    out dx, al
    mov dx, 0x1F7
    mov al, 0x20               ; READ SECTORS
    out dx, al

    ; Wait for the first data block.  The VM ATA model keeps DRQ asserted
    ; while advancing through the requested sectors, matching the PIO stream
    ; consumed below.
    mov cx, 0xFFFF
.hdd_wait:
    in al, dx
    test al, 0x01
    jnz .hdd_error
    test al, 0x80
    jnz .hdd_wait_next
    test al, 0x08
    jnz .hdd_read
.hdd_wait_next:
    dec cx
    jnz .hdd_wait
    jmp .hdd_error

.hdd_read:
    ; count sectors * 256 words/sector.  For an 8086, placing count in CH
    ; gives count*256 directly in CX.
    mov dx, 0x1F0
    xor cx, cx
    mov ch, bl
.hdd_word:
    in ax, dx
    stosw
    dec cx
    jnz .hdd_word

    xor ah, ah
    mov al, bl                 ; BIOS returns sectors transferred in AL
    push bp
    mov bp, sp
    and word [ss:bp+6], 0xFFFE ; clear caller CF in saved FLAGS
    pop bp
    iret

.hdd_reset:
    xor ah, ah
    push bp
    mov bp, sp
    and word [ss:bp+6], 0xFFFE
    pop bp
    iret

.hdd_error:
    mov ah, 0x01
    push bp
    mov bp, sp
    mov ax, [ss:bp+6]
    and ax, 0xFFFE
    add ax, 0x0001             ; set caller CF in saved FLAGS
    mov [ss:bp+6], ax
    pop bp
    iret

.private_bridge:
    int 0xF1
    iret


; INT 16h AH=00h - read keyboard character.
; Phase 7 supports the blocking read service.  The private bridge returns
; AL=ASCII and AH=scan code.
int16_handler:
    mov ax, 0x1600
    int 0xF1
    iret

; IBM-PC-style reset vector location inside a 64 KiB F000 ROM.
times 0xFFF0-($-$$) db 0
reset_vector:
    jmp 0xF000:0x0000

times 0x10000-($-$$) db 0

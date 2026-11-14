; Blackjack/T32 GPT+EXT2 startup + Sprint 18 FD/TTY SVC v0.0.20
; BIOS calls this entry with its framebuffer cursor in r4.
.section .text
.global _start
.global t32_getchar
.global t32_rtc_epoch
.global t32_halt
.extern main
.extern putchar
.extern tty_write_byte

_start:
    ; Install Blackjack's application SVC vector before entering C.
    movi r5, blackjack_svc_entry
    msr  vbr, r5

    ; Inherit the canonical cursor published by firmware. Older firmware may
    ; not publish it, so retain incoming r4 as a compatibility fallback.
    movi r5, 0x00002F00
    ldw  r7, [r5]
    jnz  r7, blackjack_cursor_inherited
    stw  r4, [r5]
blackjack_cursor_inherited:

    call main
    mov  r6, r0

    ; Hand libt32's cursor back to BIOS before returning.
    movi r5, 0x00002F00
    ldw  r4, [r5]
    mov  r0, r6
    ret

t32_rtc_epoch:
    movi r2, 0x90003008
    ldw  r0, [r2]
    ret

t32_getchar:
    movi r2, 0x90002004
t32_getchar_wait:
    ; While the shell is idle waiting for a key, the kernel still services
    ; Ethernet RX.  Preserve the getchar caller's register state around C.
    push r0
    push r1
    push r2
    push r3
    push r4
    push r5
    push r6
    push r7
    push r8
    push r9
    push r10
    push r11
    push r12
    push r14
    call blackjack_net_poll
    pop r14
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop r7
    pop r6
    pop r5
    pop r4
    pop r3
    pop r2
    pop r1
    pop r0
    ldw  r1, [r2]
    movi r3, 1
    and  r1, r1, r3
    jnz  r1, t32_getchar_ready
    movi r0, 0xfffffff5
    ret
t32_getchar_ready:
    movi r2, 0x90002008
    ldw  r0, [r2]
    ret

t32_halt:
    halt
    ret

; Kernel-side T3N1 MMIO helpers used by the small network stack.
.global t32_net_read32
t32_net_read32:
    ldw r0, [r0]
    ret
.global t32_net_write32
t32_net_write32:
    stw r1, [r0]
    movi r0, 0
    ret
.global t32_net_read8
t32_net_read8:
    ldb r0, [r0]
    ret
.global t32_net_write8
t32_net_write8:
    stb r1, [r0]
    movi r0, 0
    ret

; Raw disk/RAM helpers used by Blackjack's own read-only filesystem layer.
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
    jnz  r0, blackjack_disk_restore
    movi r8, 0x90001100
    mov  r9, r2
    movi r4, 512
blackjack_disk_copy:
    ldb  r3, [r8]
    stb  r3, [r9]
    addi r8, r8, 1
    addi r9, r9, 1
    subi r4, r4, 1
    jnz  r4, blackjack_disk_copy
    movi r0, 0
blackjack_disk_restore:
    mov  r9, r0
    movi r3, 0x9000101C
    movi r4, 0
    stw  r4, [r3]
    mov  r0, r9
    pop  r9
    pop  r8
    ret

.global t32_disk_write_raw
t32_disk_write_raw:
    push r8
    push r9
    ; Select disk device and LBA.
    movi r3, 0x9000101C
    stw  r0, [r3]
    movi r3, 0x9000100C
    stw  r1, [r3]
    ; Copy caller's 512-byte sector into the disk MMIO buffer.
    movi r8, 0x90001100
    mov  r9, r2
    movi r4, 512
blackjack_disk_write_copy:
    ldb  r3, [r9]
    stb  r3, [r8]
    addi r8, r8, 1
    addi r9, r9, 1
    subi r4, r4, 1
    jnz  r4, blackjack_disk_write_copy
    ; Command 2 = WRITE.
    movi r3, 0x90001008
    movi r4, 2
    stw  r4, [r3]
    movi r3, 0x90001010
    ldw  r0, [r3]
    mov  r9, r0
    ; Return disk selection to device zero, matching read helper behavior.
    movi r3, 0x9000101C
    movi r4, 0
    stw  r4, [r3]
    mov  r0, r9
    pop  r9
    pop  r8
    ret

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

.global t32_ram_byte_write_raw
t32_ram_byte_write_raw:
    stb r1, [r0]
    movi r0, 0
    ret


; Phase 15 fixed PCB table initialization.
.global proc_init
proc_init:
    movi r1, 0x00002400
    movi r2, 320
    movi r3, 0
proc_init_zero:
    stw  r3, [r1]
    addi r1, r1, 4
    subi r2, r2, 1
    jnz  r2, proc_init_zero

    movi r1, 0x00002400
    movi r2, 1
    stw  r2, [r1]
    addi r1, r1, 8
    stw  r2, [r1]
    ; command[32] = "shell" at PCB+40
    movi r1, 0x00002428
    movi r2, 115
    stb  r2, [r1]
    addi r1, r1, 1
    movi r2, 104
    stb  r2, [r1]
    addi r1, r1, 1
    movi r2, 101
    stb  r2, [r1]
    addi r1, r1, 1
    movi r2, 108
    stb  r2, [r1]
    addi r1, r1, 1
    stb  r2, [r1]
    addi r1, r1, 1
    movi r2, 0
    stb  r2, [r1]
    movi r1, 0x00002900
    movi r2, 2
    stw  r2, [r1]
    ; Reset TTY ANSI parser state.
    movi r1, 0x00002300
    movi r2, 0
    stw  r2, [r1]
    movi r0, 0
    ret

; Allocate and initialize a child PCB. r0 = normalized executable path.
; Returns PCB slot 1..7, or 0 when the fixed table is full.
.extern pid_allocate
.global proc_spawn
proc_spawn:
    mov  r10, r0
    movi r1, 0x000024A0
    movi r2, 1
    movi r3, 7
proc_spawn_scan:
    addi r4, r1, 8
    ldw  r5, [r4]
    jz   r5, proc_spawn_found
    addi r1, r1, 160
    addi r2, r2, 1
    subi r3, r3, 1
    jnz  r3, proc_spawn_scan
    movi r0, 0
    ret

proc_spawn_found:
    ; PID policy is implemented in kernel/pid.c.
    ; Preserve PCB slot, slot index and path across the C ABI call.
    subi r15, r15, 12
    stw  r1, [r15]
    addi r12, r15, 4
    stw  r2, [r12]
    addi r12, r15, 8
    stw  r10, [r12]
    call pid_allocate
    ldw  r1, [r15]
    addi r12, r15, 4
    ldw  r2, [r12]
    addi r12, r15, 8
    ldw  r10, [r12]
    addi r15, r15, 12
    jz   r0, proc_spawn_no_pid
    stw  r0, [r1]
    jmp  proc_spawn_pid_done
proc_spawn_no_pid:
    movi r0, 0
    ret
proc_spawn_pid_done:
    addi r6, r1, 4
    movi r7, 0x0000290C
    ldw  r7, [r7]
    movi r8, 160
    mul  r7, r7, r8
    movi r8, 0x00002400
    add  r7, r7, r8
    ldw  r7, [r7]
    stw  r7, [r6]
    addi r6, r1, 8
    movi r7, 1
    stw  r7, [r6]
    addi r6, r1, 12
    movi r8, 0
    stw  r8, [r6]
    ; Initial saved context: PC, SP, STATUS, CONTROL.
    addi r6, r1, 16
    movi r7, 0x00068000
    stw  r7, [r6]
    addi r6, r1, 20
    movi r7, 0x0007F000
    stw  r7, [r6]
    addi r6, r1, 24
    movi r7, 0
    stw  r7, [r6]
    addi r6, r1, 28
    stw  r7, [r6]
    addi r6, r1, 32
    movi r7, 0x00068000
    stw  r7, [r6]
    addi r6, r1, 36
    movi r7, 0x00002908
    ldw  r7, [r7]
    stw  r7, [r6]

    ; command[32] from normalized path, always NUL terminated.
    addi r6, r1, 40
    movi r7, 31
proc_spawn_name:
    ldb  r8, [r10]
    stb  r8, [r6]
    jz   r8, proc_spawn_regs
    addi r10, r10, 1
    addi r6, r6, 1
    subi r7, r7, 1
    jnz  r7, proc_spawn_name
    movi r8, 0
    stb  r8, [r6]

proc_spawn_regs:
    ; saved r0..r15 storage starts at PCB+72. Initial image context is zeroed.
    addi r6, r1, 72
    movi r7, 16
    movi r8, 0
proc_spawn_zero_regs:
    stw  r8, [r6]
    addi r6, r6, 4
    subi r7, r7, 1
    jnz  r7, proc_spawn_zero_regs
    mov  r0, r2
    ret

; Phase 15 process trampoline.
; The flat image is still loaded at 0x00068000, but it now executes on its own
; process stack. 0x2904 is kernel bookkeeping outside the PCB table and holds
; the shell stack pointer while the child is active.
.global t32_exec_local
t32_exec_local:
    movi r12, 0x00002904
    stw  r15, [r12]
    movi r15, 0x0007F000
    call 0x00068000
    mov  r11, r0
    movi r12, 0x00002904
    ldw  r15, [r12]
    mov  r0, r11
    ret



; Phase 17 foreground process launcher.  Ordinary external commands now use
; the same synthetic process context and SVC scheduler path as schedtest.
; Slot 1 is the foreground child.  If it yields with no other runnable process,
; the scheduler simply restores the same context.
.global proc_foreground_start
proc_foreground_start:
    ; Preserve shell stack until the foreground child exits.
    movi r12, 0x00002904
    stw  r15, [r12]

    ; Build slot 1 context at the standard process stack.
    movi r10, 0x0007EFB8
    mov  r11, r10
    movi r12, 18
    movi r13, 0
proc_foreground_zero:
    stw  r13, [r11]
    addi r11, r11, 4
    subi r12, r12, 1
    jnz  r12, proc_foreground_zero

    ; r14 is the initial application return address.  Legacy flat programs
    ; return normally; the trampoline converts that return into process exit.
    movi r11, blackjack_process_return
    stw  r11, [r10]
    movi r11, 0x00068000
    movi r12, 0x0007EFFC
    stw  r11, [r12]
    movi r11, 0x000024B4
    stw  r10, [r11]
    movi r11, 0x000024A8
    movi r12, 1
    stw  r12, [r11]

    ; Current slot = 1.
    movi r11, 0x0000290C
    movi r12, 1
    stw  r12, [r11]
    movi r15, 0x0007EFB8
    jmp  blackjack_sched_restore

blackjack_process_return:
    ; Application returned r0 status through its normal ABI.
    mov  r1, r0
    movi r0, 3
    svc
    halt

; Sprint 27 foreground launcher for the long-lived high image (future /bin/sh).
; Slot 1 executes at 0x70000 while ordinary spawned children use 0x68000.
.global proc_foreground_start_hi
proc_foreground_start_hi:
    movi r12, 0x00002904
    stw  r15, [r12]
    movi r10, 0x0007FFB8
    mov  r11, r10
    movi r12, 18
    movi r13, 0
proc_foreground_hi_zero:
    stw  r13, [r11]
    addi r11, r11, 4
    subi r12, r12, 1
    jnz  r12, proc_foreground_hi_zero
    movi r11, blackjack_process_return
    stw  r11, [r10]
    movi r11, 0x00070000
    movi r12, 0x0007FFFC
    stw  r11, [r12]
    movi r11, 0x000024B4
    stw  r10, [r11]
    movi r11, 0x000024A8
    movi r12, 1
    stw  r12, [r11]
    movi r11, 0x0000290C
    movi r12, 1
    stw  r12, [r11]
    movi r15, 0x0007FFB8
    jmp  blackjack_sched_restore

; Phase 16/17 cooperative scheduler.
; Slots 1 and 2 are the two resident workers.  A saved process stack contains
; r14..r0 followed by the hardware IRET frame (CONTROL, STATUS, PC).
.global proc_coop_start
proc_coop_start:
    ; Preserve the shell call stack so the last exiting worker can return here.
    movi r12, 0x00002904
    stw  r15, [r12]

    ; Worker 1 context: slot 1, entry 0x60000, stack top 0x7F000.
    movi r10, 0x0007EFB8
    mov  r11, r10
    movi r12, 18
    movi r13, 0
proc_coop_zero1:
    stw  r13, [r11]
    addi r11, r11, 4
    subi r12, r12, 1
    jnz  r12, proc_coop_zero1
    movi r11, 0x00068000
    movi r12, 0x0007EFFC
    stw  r11, [r12]
    movi r11, 0x000024B4
    stw  r10, [r11]
    movi r11, 0x000024A8
    movi r12, 1
    stw  r12, [r11]

    ; Worker 2 context: slot 2, entry 0x68000, stack top 0x7D000.
    movi r10, 0x0007CFB8
    mov  r11, r10
    movi r12, 18
    movi r13, 0
proc_coop_zero2:
    stw  r13, [r11]
    addi r11, r11, 4
    subi r12, r12, 1
    jnz  r12, proc_coop_zero2
    movi r11, 0x00070000
    movi r12, 0x0007CFFC
    stw  r11, [r12]
    movi r11, 0x00002554
    stw  r10, [r11]
    movi r11, 0x00002548
    movi r12, 3
    stw  r12, [r11]

    ; Current slot = 1 and restore its synthetic context.
    movi r11, 0x0000290C
    movi r12, 1
    stw  r12, [r11]
    movi r15, 0x0007EFB8
    jmp  blackjack_sched_restore

; Service 2: cooperative yield. Hardware SVC frame is already on this process's
; stack. Save all general registers on that stack and switch to the other PCB.
blackjack_svc_yield:
    push r0
    push r1
    push r2
    push r3
    push r4
    push r5
    push r6
    push r7
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    mov  r0, r15
    call blackjack_sched_yield_prepare
    mov  r15, r0
    jmp  blackjack_sched_restore

; wait(pid,&status): helper either reaps immediately or marks this process WAITING
; and selects a runnable child. r0 returns the stack to restore.
blackjack_svc_wait:
    push r0
    push r1
    push r2
    push r3
    push r4
    push r5
    push r6
    push r7
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    mov  r3, r15
    mov  r0, r1
    mov  r1, r2
    mov  r2, r3
    call blackjack_sched_wait_prepare
    mov  r15, r0
    jmp  blackjack_sched_restore

blackjack_svc_exit:
    push r0
    push r1
    push r2
    push r3
    push r4
    push r5
    push r6
    push r7
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    ; saved user r1 (exit status) is 48 bytes above current stack.
    mov  r2, r15
    addi r2, r2, 48
    ldw  r1, [r2]
    mov  r0, r15
    call blackjack_sched_exit_prepare
    jz   r0, blackjack_sched_done
    mov  r15, r0
    jmp  blackjack_sched_restore

blackjack_sched_done:
    movi r12, 0x00002904
    ldw  r15, [r12]
    ret

blackjack_sched_restore:
    pop  r14
    pop  r13
    pop  r12
    pop  r11
    pop  r10
    pop  r9
    pop  r7
    pop  r6
    pop  r5
    pop  r4
    pop  r3
    pop  r2
    pop  r1
    pop  r0
    pop  r8
    iret

.extern blackjack_sched_yield_prepare
.extern blackjack_sched_wait_prepare
.extern blackjack_sched_exit_prepare
.extern blackjack_sys_kill_process
.extern blackjack_sys_waitnohang
.extern blackjack_sys_ps
.extern blackjack_sys_getuid
.extern blackjack_sys_set_child_uid
.extern blackjack_sys_getdents
.extern blackjack_sys_stat
.extern blackjack_sys_open
.extern blackjack_sys_open_tty
.extern blackjack_sys_close
.extern blackjack_sys_read_file
.extern blackjack_pipe_write
.extern blackjack_pipe_write_block
.extern blackjack_pipe_read
.extern blackjack_sys_pipe
.extern blackjack_sys_dup2
.extern blackjack_sys_write_file
.extern blackjack_sys_mkdir
.extern blackjack_sys_rmdir
.extern blackjack_sys_unlink
.extern blackjack_sys_list
.extern blackjack_sys_getargs
.extern blackjack_sys_spawn
.extern blackjack_sys_chdir
.extern blackjack_net_poll
.extern blackjack_sys_ping
.extern blackjack_sys_udp_bind
.extern blackjack_sys_udp_send
.extern blackjack_sys_udp_recv
.extern blackjack_sys_netstat
.extern blackjack_sys_console_cell

; Application SVC entry.
; Service 1: write(fd, buffer, length)
; Service 2: cooperative yield
; Service 3: exit(status)
; Service 4: read(fd, buffer, length)
; Service 9: open(path, flags) -- Sprint 1 supports /dev/tty and /dev/console
; Service 10: close(fd)
; Service 16: spawn(path, args) -- create runnable child, return PID
; Service 17: wait(pid, &status) -- block until child exits, reap, return PID
; Service 18: chdir(path) -- replace caller cwd inode
; Per-process FD table: 0x2200 + slot*32, eight 32-bit descriptor kinds.
; kind 1 = TTY.  0/1/2 are installed by blackjack_fd_reset() before launch.
blackjack_svc_entry:
    push r8
    mov  r8, r0
    subi r8, r8, 2
    jz   r8, blackjack_svc_yield
    mov  r8, r0
    subi r8, r8, 3
    jz   r8, blackjack_svc_exit
    mov  r8, r0
    subi r8, r8, 17
    jz   r8, blackjack_svc_wait
    pop  r8

    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14

    mov  r8, r0
    mov  r9, r8
    subi r9, r9, 1
    jz   r9, blackjack_svc_write
    mov  r9, r8
    subi r9, r9, 4
    jz   r9, blackjack_svc_read
    mov  r9, r8
    subi r9, r9, 9
    jz   r9, blackjack_svc_open
    mov  r9, r8
    subi r9, r9, 10
    jz   r9, blackjack_svc_close
    mov  r9, r8
    subi r9, r9, 11
    jz   r9, blackjack_svc_getargs
    mov  r9, r8
    subi r9, r9, 12
    jz   r9, blackjack_svc_mkdir
    mov  r9, r8
    subi r9, r9, 13
    jz   r9, blackjack_svc_rmdir
    mov  r9, r8
    subi r9, r9, 14
    jz   r9, blackjack_svc_unlink
    mov  r9, r8
    subi r9, r9, 15
    jz   r9, blackjack_svc_list
    mov  r9, r8
    subi r9, r9, 16
    jz   r9, blackjack_svc_spawn
    mov  r9, r8
    subi r9, r9, 18
    jz   r9, blackjack_svc_chdir
    mov  r9, r8
    subi r9, r9, 19
    jz   r9, blackjack_svc_kill
    mov  r9, r8
    subi r9, r9, 20
    jz   r9, blackjack_svc_waitnohang
    mov  r9, r8
    subi r9, r9, 21
    jz   r9, blackjack_svc_memsize
    mov  r9, r8
    subi r9, r9, 22
    jz   r9, blackjack_svc_poweroff
    mov  r9, r8
    subi r9, r9, 23
    jz   r9, blackjack_svc_ps
    mov  r9, r8
    subi r9, r9, 24
    jz   r9, blackjack_svc_getdents
    mov  r9, r8
    subi r9, r9, 25
    jz   r9, blackjack_svc_stat
    mov  r9, r8
    subi r9, r9, 26
    jz   r9, blackjack_svc_ioctl
    mov  r9, r8
    subi r9, r9, 27
    jz   r9, blackjack_svc_ping
    mov  r9, r8
    subi r9, r9, 28
    jz   r9, blackjack_svc_getpid
    mov r9, r8
    subi r9, r9, 29
    jz r9, blackjack_svc_pipe
    mov r9, r8
    subi r9, r9, 30
    jz r9, blackjack_svc_dup2
    mov r9, r8
    subi r9, r9, 31
    jz r9, blackjack_svc_getuid
    mov r9, r8
    subi r9, r9, 32
    jz r9, blackjack_svc_set_child_uid
    mov r9, r8
    subi r9, r9, 33
    jz r9, blackjack_svc_udp_bind
    mov r9, r8
    subi r9, r9, 34
    jz r9, blackjack_svc_udp_send
    mov r9, r8
    subi r9, r9, 35
    jz r9, blackjack_svc_udp_recv
    mov r9, r8
    subi r9, r9, 36
    jz r9, blackjack_svc_netstat
    mov r9, r8
    subi r9, r9, 37
    jz r9, blackjack_svc_console_cell
    jmp  blackjack_svc_bad

; r1=fd. Return r8 = descriptor kind.
blackjack_fd_lookup:
    movi r8, 0x0000290C
    ldw  r8, [r8]
    movi r9, 32
    mul  r8, r8, r9
    movi r9, 0x00002200
    add  r8, r8, r9
    movi r9, 4
    mul  r10, r1, r9
    add  r8, r8, r10
    ldw  r8, [r8]
    ret

blackjack_svc_write:
    call blackjack_fd_lookup
    mov r12,r8
    subi r12,r12,5
    jz r12,blackjack_svc_write_pipe
    mov  r12, r8
    subi r12, r12, 2
    jz   r12, blackjack_svc_write_regular
    subi r8, r8, 1
    jnz  r8, blackjack_svc_bad
    mov  r9, r2
    mov  r10, r3
    mov  r11, r3
blackjack_svc_write_loop:
    jz   r10, blackjack_svc_write_done
    ldb  r0, [r9]
    ; C owns ANSI parsing and console policy. Preserve the write loop.
    push r9
    push r10
    push r11
    call tty_write_byte
    pop  r11
    pop  r10
    pop  r9
    addi r9, r9, 1
    subi r10, r10, 1
    jmp  blackjack_svc_write_loop
blackjack_svc_write_done:
    mov  r0, r11
    jmp  blackjack_svc_return
blackjack_svc_write_pipe:
    push r1
    push r2
    push r3
    mov r0,r1
    mov r1,r2
    mov r2,r3
    call blackjack_pipe_write_block
    pop r3
    pop r2
    pop r1
    mov r12,r0
    addi r12,r12,11
    jnz r12,blackjack_svc_return
    addi r12,r15,36
    ldw r13,[r12]
    subi r13,r13,4
    stw r13,[r12]
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    movi r0,1
    push r8
    jmp blackjack_svc_yield
blackjack_svc_write_regular:
    mov  r0, r1
    mov  r1, r2
    mov  r2, r3
    call blackjack_sys_write_file
    jmp  blackjack_svc_return

blackjack_svc_read:
    call blackjack_fd_lookup
    mov r12,r8
    subi r12,r12,4
    jz r12,blackjack_svc_read_pipe
    mov  r12, r8
    subi r12, r12, 2
    jz   r12, blackjack_svc_read_regular
    subi r8, r8, 1
    jnz  r8, blackjack_svc_bad
    mov  r9, r2
    mov  r10, r3
    mov  r11, r3
blackjack_svc_read_loop:
    jz   r10, blackjack_svc_read_done
    call t32_getchar
    movi r12, 0xfffffff5
    sub  r12, r0, r12
    jz   r12, blackjack_svc_read_eagain
    stb  r0, [r9]
    addi r9, r9, 1
    subi r10, r10, 1
    jmp  blackjack_svc_read_loop
blackjack_svc_read_eagain:
    movi r0, 0xfffffff5
    jmp blackjack_svc_return
blackjack_svc_read_done:
    mov  r0, r11
    jmp  blackjack_svc_return
blackjack_svc_read_pipe:
    mov r0,r1
    mov r1,r2
    mov r2,r3
    call blackjack_pipe_read
    jmp blackjack_svc_return
blackjack_svc_read_regular:
    mov  r0, r1
    mov  r1, r2
    mov  r2, r3
    call blackjack_sys_read_file
    jmp  blackjack_svc_return

blackjack_svc_open:
    ; Accept /dev/tty or /dev/console. r1 points at pathname.
    mov  r8, r1
    movi r9, blackjack_path_tty
    call blackjack_path_equal
    jnz  r0, blackjack_svc_open_alloc
    mov  r8, r1
    movi r9, blackjack_path_console
    call blackjack_path_equal
    jnz  r0, blackjack_svc_open_alloc
    mov  r0, r1
    mov  r1, r2
    call blackjack_sys_open
    jmp  blackjack_svc_return
blackjack_svc_open_alloc:
    ; TTY allocation now uses the same GFD ownership as files and pipes.
    call blackjack_sys_open_tty
    jmp blackjack_svc_return

blackjack_svc_close:
    mov r0,r1
    call blackjack_sys_close
    jmp blackjack_svc_return

blackjack_svc_pipe:
    mov r0,r1
    call blackjack_sys_pipe
    jmp blackjack_svc_return

blackjack_svc_dup2:
    mov r0,r1
    mov r1,r2
    call blackjack_sys_dup2
    jmp blackjack_svc_return

blackjack_svc_getpid:
    ; Current slot at 0x290C; PCB PID at 0x2400 + slot*160.
    movi r8, 0x0000290C
    ldw  r8, [r8]
    movi r9, 160
    mul  r8, r8, r9
    movi r9, 0x00002400
    add  r8, r8, r9
    ldw  r0, [r8]
    jmp  blackjack_svc_return

blackjack_svc_getargs:
    mov  r0, r1
    mov  r1, r2
    call blackjack_sys_getargs
    jmp  blackjack_svc_return
blackjack_svc_mkdir:
    mov  r0, r1
    call blackjack_sys_mkdir
    jmp  blackjack_svc_return
blackjack_svc_rmdir:
    mov  r0, r1
    call blackjack_sys_rmdir
    jmp  blackjack_svc_return
blackjack_svc_unlink:
    mov  r0, r1
    call blackjack_sys_unlink
    jmp  blackjack_svc_return
blackjack_svc_list:
    mov  r0, r1
    mov  r1, r2
    call blackjack_sys_list
    jmp  blackjack_svc_return
blackjack_svc_spawn:
    ; Stabilize both userspace pointers before entering C. Kernel C currently
    ; runs on the process stack, so a caller-local pathname cannot safely be
    ; dereferenced after a deep C call frame has been established.
    movi r10, 0x00005700
    movi r11, 255
blackjack_svc_spawn_copy_path:
    ldb  r12, [r1]
    stb  r12, [r10]
    jz   r12, blackjack_svc_spawn_path_done
    addi r1, r1, 1
    addi r10, r10, 1
    subi r11, r11, 1
    jnz  r11, blackjack_svc_spawn_copy_path
    movi r12, 0
    stb  r12, [r10]
blackjack_svc_spawn_path_done:
    movi r10, 0x00005800
    movi r11, 255
blackjack_svc_spawn_copy_args:
    ldb  r12, [r2]
    stb  r12, [r10]
    jz   r12, blackjack_svc_spawn_args_done
    addi r2, r2, 1
    addi r10, r10, 1
    subi r11, r11, 1
    jnz  r11, blackjack_svc_spawn_copy_args
    movi r12, 0
    stb  r12, [r10]
blackjack_svc_spawn_args_done:
    movi r0, 0x00005700
    movi r1, 0x00005800
    call blackjack_sys_spawn
    jmp  blackjack_svc_return
blackjack_svc_chdir:
    mov  r0, r1
    call blackjack_sys_chdir
    jmp  blackjack_svc_return
blackjack_svc_kill:
    mov  r0, r1
    mov  r1, r2
    call blackjack_sys_kill_process
    jmp blackjack_svc_return
blackjack_svc_waitnohang:
    call blackjack_sys_waitnohang
    jmp blackjack_svc_return
blackjack_svc_getuid:
    call blackjack_sys_getuid
    jmp blackjack_svc_return
blackjack_svc_set_child_uid:
    mov r0, r1
    mov r1, r2
    call blackjack_sys_set_child_uid
    jmp blackjack_svc_return
blackjack_svc_ps:
    mov r0, r1
    call blackjack_sys_ps
    jmp blackjack_svc_return
blackjack_svc_getdents:
    mov r0, r1
    mov r1, r2
    mov r2, r3
    call blackjack_sys_getdents
    jmp blackjack_svc_return
blackjack_svc_stat:
    mov r0, r1
    mov r1, r2
    call blackjack_sys_stat
    jmp blackjack_svc_return
blackjack_svc_ping:
    mov r0, r1
    call blackjack_sys_ping
    jmp blackjack_svc_return
blackjack_svc_udp_bind:
    mov r0, r1
    call blackjack_sys_udp_bind
    jmp blackjack_svc_return
blackjack_svc_udp_send:
    mov r0, r1
    call blackjack_sys_udp_send
    jmp blackjack_svc_return
blackjack_svc_udp_recv:
    mov r0, r1
    call blackjack_sys_udp_recv
    jmp blackjack_svc_return
blackjack_svc_netstat:
    mov r0, r1
    call blackjack_sys_netstat
    jmp blackjack_svc_return
blackjack_svc_console_cell:
    mov r0, r1
    call blackjack_sys_console_cell
    jmp blackjack_svc_return

blackjack_svc_ioctl:
    ; Linux-shaped networking ioctl subset. r2=request, r3=caller buffer.
    mov r8, r2
    movi r9, 0x8913
    sub r8, r8, r9
    jz r8, blackjack_ioctl_flags
    mov r8, r2
    movi r9, 0x8914
    sub r8, r8, r9
    jz r8, blackjack_ioctl_set_flags
    mov r8, r2
    movi r9, 0x8916
    sub r8, r8, r9
    jz r8, blackjack_ioctl_set_addr
    mov r8, r2
    movi r9, 0x891c
    sub r8, r8, r9
    jz r8, blackjack_ioctl_set_netmask
    mov r8, r2
    movi r9, 0x890b
    sub r8, r8, r9
    jz r8, blackjack_ioctl_set_route
    mov r8, r2
    movi r9, 0x8927
    sub r8, r8, r9
    jz r8, blackjack_ioctl_hwaddr
    mov r8, r2
    movi r9, 0x8915
    sub r8, r8, r9
    jz r8, blackjack_ioctl_addr
    mov r8, r2
    movi r9, 0x891b
    sub r8, r8, r9
    jz r8, blackjack_ioctl_netmask
    mov r8, r2
    movi r9, 0x89f0
    sub r8, r8, r9
    jz r8, blackjack_ioctl_route
    mov r8, r2
    movi r9, 0x89f1
    sub r8, r8, r9
    jz r8, blackjack_ioctl_arp_enum
    mov r8, r2
    movi r9, 0x89f2
    sub r8, r8, r9
    jz r8, blackjack_ioctl_arp_set
    jmp blackjack_svc_bad
blackjack_ioctl_name:
    movi r8, 101
    stb r8, [r3]
    addi r3, r3, 1
    movi r8, 116
    stb r8, [r3]
    addi r3, r3, 1
    movi r8, 104
    stb r8, [r3]
    addi r3, r3, 1
    movi r8, 48
    stb r8, [r3]
    addi r3, r3, 1
    movi r8, 0
    stb r8, [r3]
    ret
blackjack_ioctl_flags:
    mov r12, r3
    call blackjack_ioctl_name
    mov r3, r12
    addi r3, r3, 16
    movi r9, 0x00005b0c
    ldw r8, [r9]
    movi r9, 0x90005004
    ldw r10, [r9]
    movi r9, 2
    and r10, r10, r9
    jz r10, blackjack_ioctl_flags_store
    movi r9, 4
    or r8, r8, r9
blackjack_ioctl_flags_store:
    stw r8, [r3]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_set_flags:
    addi r3, r3, 16
    ldw r8, [r3]
    movi r9, 0x00005b0c
    stw r8, [r9]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_hwaddr:
    mov r12, r3
    call blackjack_ioctl_name
    mov r3, r12
    addi r3, r3, 16
    ; T3N1 exposes MAC_LO/MAC_HI as 32-bit MMIO registers.
    ; MMIO byte loads are not part of the device contract, so fetch words
    ; and copy their little-endian bytes into the ioctl result.
    movi r8, 0x90005014
    ldw r10, [r8]
    stw r10, [r3]
    addi r3, r3, 4
    movi r8, 0x90005018
    ldw r10, [r8]
    stw r10, [r3]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_addr:
    mov r12, r3
    call blackjack_ioctl_name
    mov r3, r12
    addi r3, r3, 16
    movi r9, 0x00005b00
    ldw r8, [r9]
    stw r8, [r3]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_set_addr:
    addi r3, r3, 16
    ldw r8, [r3]
    movi r9, 0x00005b00
    stw r8, [r9]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_netmask:
    mov r12, r3
    call blackjack_ioctl_name
    mov r3, r12
    addi r3, r3, 16
    movi r9, 0x00005b04
    ldw r8, [r9]
    stw r8, [r3]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_set_netmask:
    addi r3, r3, 16
    ldw r8, [r3]
    movi r9, 0x00005b04
    stw r8, [r9]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_route:
    ; compact route enumeration: index 0 = connected subnet, index 1 = default
    ldw r8, [r3]
    jz r8, blackjack_ioctl_route_connected
    subi r8, r8, 1
    jz r8, blackjack_ioctl_route_default
    jmp blackjack_ioctl_none
blackjack_ioctl_route_connected:
    addi r3, r3, 4
    movi r9, 0x00005b00
    ldw r8, [r9]
    movi r9, 0x00005b04
    ldw r10, [r9]
    and r8, r8, r10
    stw r8, [r3]
    addi r3, r3, 4
    movi r8, 0
    stw r8, [r3]
    addi r3, r3, 4
    stw r10, [r3]
    addi r3, r3, 4
    movi r8, 0
    stw r8, [r3]
    addi r3, r3, 4
    call blackjack_ioctl_name
    movi r0, 1
    jmp blackjack_svc_return
blackjack_ioctl_route_default:
    movi r9, 0x00005b08
    ldw r10, [r9]
    jz r10, blackjack_ioctl_none
    addi r3, r3, 4
    movi r8, 0
    stw r8, [r3]
    addi r3, r3, 4
    stw r10, [r3]
    addi r3, r3, 4
    movi r8, 0
    stw r8, [r3]
    addi r3, r3, 4
    movi r8, 0
    stw r8, [r3]
    addi r3, r3, 4
    call blackjack_ioctl_name
    movi r0, 1
    jmp blackjack_svc_return
blackjack_ioctl_set_route:
    ; Blackjack uses Linux SIOCADDRT request number with a compact phase-21
    ; buffer: gateway at offset 8.  Full Linux rtentry ABI can come later.
    addi r3, r3, 8
    ldw r8, [r3]
    movi r9, 0x00005b08
    stw r8, [r9]
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_arp_enum:
    ldw r14, [r3]
    movi r8, 0x00005c00
    movi r9, 8
blackjack_ioctl_arp_scan:
    ldw r10, [r8]
    jz r10, blackjack_ioctl_arp_nextslot
    jz r14, blackjack_ioctl_arp_found
    subi r14, r14, 1
blackjack_ioctl_arp_nextslot:
    addi r8, r8, 16
    subi r9, r9, 1
    jnz r9, blackjack_ioctl_arp_scan
    jmp blackjack_ioctl_none
blackjack_ioctl_arp_found:
    addi r8, r8, 4
    ldw r10, [r8]
    addi r3, r3, 4
    stw r10, [r3]
    addi r8, r8, 4
    addi r3, r3, 4
    movi r9, 6
blackjack_ioctl_arp_copy:
    ldb r10, [r8]
    stb r10, [r3]
    addi r8, r8, 1
    addi r3, r3, 1
    subi r9, r9, 1
    jnz r9, blackjack_ioctl_arp_copy
    addi r3, r3, 2
    call blackjack_ioctl_name
    movi r0, 1
    jmp blackjack_svc_return
blackjack_ioctl_arp_set:
    mov r14, r3
    ldw r12, [r3]
    movi r8, 0x00005c00
    movi r9, 8
    movi r11, 0
blackjack_ioctl_arp_set_scan:
    ldw r10, [r8]
    jz r10, blackjack_ioctl_arp_remember_free
    addi r3, r8, 4
    ldw r10, [r3]
    sub r10, r10, r12
    jz r10, blackjack_ioctl_arp_set_found
    jmp blackjack_ioctl_arp_set_next
blackjack_ioctl_arp_remember_free:
    jnz r11, blackjack_ioctl_arp_set_next
    mov r11, r8
blackjack_ioctl_arp_set_next:
    addi r8, r8, 16
    subi r9, r9, 1
    jnz r9, blackjack_ioctl_arp_set_scan
    mov r8, r11
    jz r8, blackjack_svc_bad
blackjack_ioctl_arp_set_found:
    movi r10, 1
    stw r10, [r8]
    addi r8, r8, 4
    stw r12, [r8]
    addi r8, r8, 4
    mov r3, r14
    addi r3, r3, 4
    movi r9, 6
blackjack_ioctl_arp_set_copy:
    ldb r10, [r3]
    stb r10, [r8]
    addi r3, r3, 1
    addi r8, r8, 1
    subi r9, r9, 1
    jnz r9, blackjack_ioctl_arp_set_copy
    movi r0, 0
    jmp blackjack_svc_return
blackjack_ioctl_none:
    movi r0, 0
    jmp blackjack_svc_return
blackjack_svc_memsize:
    movi r10, 0x9000400C
    ldw  r0, [r10]
    jmp blackjack_svc_return
blackjack_svc_poweroff:
    movi r10, 0x90004008
    movi r11, 1
    stw  r11, [r10]
    movi r0, 0
    jmp blackjack_svc_return

; r8=string A, r9=string B, returns r0=1 equal / 0 different.
blackjack_path_equal:
blackjack_path_equal_loop:
    ldb  r10, [r8]
    ldb  r11, [r9]
    xor  r12, r10, r11
    jnz  r12, blackjack_path_not_equal
    jz   r10, blackjack_path_equal_yes
    addi r8, r8, 1
    addi r9, r9, 1
    jmp  blackjack_path_equal_loop
blackjack_path_equal_yes:
    movi r0, 1
    ret
blackjack_path_not_equal:
    movi r0, 0
    ret

blackjack_svc_bad:
    movi r0, 0xffffffff
blackjack_svc_return:
    pop  r14
    pop  r13
    pop  r12
    pop  r11
    pop  r10
    pop  r9
    pop  r8
    iret

.section .data
blackjack_path_tty:
    .byte 47,100,101,118,47,116,116,121,0
blackjack_path_console:
    .byte 47,100,101,118,47,99,111,110,115,111,108,101,0

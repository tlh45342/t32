#ifndef BLACKJACK_PROCESS_H
#define BLACKJACK_PROCESS_H

/* Blackjack/T32 process ABI. Current running kernel has eight PCB slots.
 * Target capacity is 32; relocation and bank validation are prerequisites.
 */
#define PROCESS_MAX 8
#define PROCESS_TARGET_MAX 32
#define PROCESS_PCB_BASE 0x00002400
#define PROCESS_PCB_SIZE 160
#define PROCESS_PID_NEXT_ADDR 0x00002900
#define PROCESS_CURRENT_SLOT_ADDR 0x0000290C
#define PROCESS_PID_MIN 2
#define PROCESS_PID_MAX 32768

#define PROCESS_FREE 0
#define PROCESS_RUNNING 1
#define PROCESS_ZOMBIE 2
#define PROCESS_RUNNABLE 3
#define PROCESS_WAITING 4

/* PCB offsets, in bytes. Keep synchronized with src/start.s. */
#define PROCESS_OFF_PID 0
#define PROCESS_OFF_PPID 4
#define PROCESS_OFF_STATE 8
#define PROCESS_OFF_EXIT_STATUS 12
#define PROCESS_OFF_PC 16
#define PROCESS_OFF_SP 20
#define PROCESS_OFF_STATUS 24
#define PROCESS_OFF_CONTROL 28
#define PROCESS_OFF_ENTRY 32
#define PROCESS_OFF_IMAGE_SIZE 36
#define PROCESS_OFF_COMMAND 40
#define PROCESS_OFF_REGISTERS 72
#define PROCESS_OFF_CWD 136
#define PROCESS_OFF_WAIT_PID 140
#define PROCESS_OFF_WAIT_STATUS_PTR 144
#define PROCESS_OFF_KERNEL_SP 148
#define PROCESS_OFF_USER_SP 152
#define PROCESS_OFF_STACK_FLAGS 156

/* This describes the current 160-byte PCB, not a new ABI. */
typedef struct process {
    int pid;
    int ppid;
    int state;
    int exit_status;
    int pc;
    int sp;
    int status;
    int control;
    int entry;
    int image_size;
    char command[32];
    int registers[16];
    int cwd_inode;
    int wait_pid;
    int wait_status_ptr;
    int kernel_sp;
    int user_sp;
    int stack_flags;
} process_t;

int process_slot_address(int slot);
int process_current_slot(void);
int process_find_pid(int pid);
int process_next_runnable(int after);
int process_count_active(void);
int process_reap_slot(int slot);
int process_kernel_sp(int slot);
int process_user_sp(int slot);
int process_stack_flags(int slot);
int process_set_stack_context(int slot,int ksp,int usp,int flags);

#endif

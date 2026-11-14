/* Process table operations for Blackjack/T32.
 * Do not increase the eight-slot limit until PCB memory and bank layout are relocated.
 */
/* PCB constants are literal until t32-cc supports preprocessing. */

int process_word(int address)
{
    int *p;
    p = address;
    return *p;
}
int process_store(int address, int value)
{
    int *p;
    p = address;
    *p = value;
    return 0;
}
int process_slot_address(int slot)
{
    if (slot < 0) return 0;
    if (slot >= 8) return 0;
    return 0x00002400 + slot * 160;
}
int process_current_slot(void)
{
    return process_word(0x0000290C);
}
int process_find_pid(int pid)
{
    int slot;
    int base;
    if (pid <= 0) return 0;
    for (slot = 1; slot < 8; slot = slot + 1) {
        base = process_slot_address(slot);
        if (process_word(base + 8) != 0) {
            if (process_word(base + 0) == pid)
                return slot;
        }
    }
    return 0;
}
int process_next_runnable(int after)
{
    int n;
    int slot;
    int base;
    for (n = 1; n < 8; n = n + 1) {
        slot = after + n;
        while (slot >= 8)
            slot = slot - (8 - 1);
        base = process_slot_address(slot);
        if (process_word(base + 8) == 3)
            return slot;
    }
    return 0;
}
int process_count_active(void)
{
    int slot;
    int count;
    int base;
    count = 0;
    for (slot = 0; slot < 8; slot = slot + 1) {
        base = process_slot_address(slot);
        if (process_word(base + 8) != 0)
            count = count + 1;
    }
    return count;
}

/* PCB field access is owned here; scheduler does not know the layout. */
int process_pid(int slot){return process_word(process_slot_address(slot));}
int process_parent_pid(int slot){return process_word(process_slot_address(slot)+4);}
int process_state(int slot){return process_word(process_slot_address(slot)+8);}
int process_set_state(int slot,int state){return process_store(process_slot_address(slot)+8,state);}
int process_exit_status(int slot){return process_word(process_slot_address(slot)+12);}
int process_set_exit_status(int slot,int status){return process_store(process_slot_address(slot)+12,status);}
int process_saved_sp(int slot){return process_word(process_slot_address(slot)+20);}
int process_set_saved_sp(int slot,int sp){return process_store(process_slot_address(slot)+20,sp);}
int process_wait_pid(int slot){return process_word(process_slot_address(slot)+140);}
int process_wait_status_ptr(int slot){return process_word(process_slot_address(slot)+144);}
int process_set_wait(int slot,int pid,int statusp){process_store(process_slot_address(slot)+140,pid);return process_store(process_slot_address(slot)+144,statusp);}
int process_set_current_slot(int slot){return process_store(0x0000290C,slot);}
/* No resource cleanup: caller must release descriptors first. */
int process_clear_slot(int slot){int b;if(slot<=0)return -1;if(slot>=8)return -1;b=process_slot_address(slot);process_store(b,0);process_store(b+4,0);process_store(b+8,0);process_store(b+12,0);process_store(b+148,0);process_store(b+152,0);process_store(b+156,0);return 0;}

/* Reserved PCB words 148..159 hold future split-stack context.
 * These are metadata only until the T32 exception path is migrated. */
int process_kernel_sp(int slot){return process_word(process_slot_address(slot)+148);}
int process_user_sp(int slot){return process_word(process_slot_address(slot)+152);}
int process_stack_flags(int slot){return process_word(process_slot_address(slot)+156);}
int process_set_stack_context(int slot,int ksp,int usp,int flags)
{
 int b;if(slot<=0)return -1;if(slot>=8)return -1;
 if(ksp<0)return -1;if(usp<0)return -1;
 if(ksp%4!=0)return -1;if(usp%4!=0)return -1;
 b=process_slot_address(slot);
 process_store(b+148,ksp);process_store(b+152,usp);
 process_store(b+156,flags);return 0;
}

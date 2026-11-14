/* Blackjack scheduler policy in C. Register frames remain in T32 start.s. */
extern int process_current_slot(void);
extern int process_slot_address(int slot);
extern int process_find_pid(int pid);
extern int process_next_runnable(int after);
extern int process_set_memory_bank(int bank);
extern int process_saved_r0_address(int sp);
extern int process_reap_slot(int slot);
extern int blackjack_fd_release_all(int slot);
extern int mem_u32(int address);
extern int t32_ram_word_write_raw(int address,int value);

extern int process_pid(int slot);
extern int process_parent_pid(int slot);
extern int process_state(int slot);
extern int process_set_state(int slot,int state);
extern int process_exit_status(int slot);
extern int process_set_exit_status(int slot,int status);
extern int process_saved_sp(int slot);
extern int process_set_saved_sp(int slot,int sp);
extern int process_wait_pid(int slot);
extern int process_wait_status_ptr(int slot);
extern int process_set_wait(int slot,int pid,int statusp);
extern int process_set_current_slot(int slot);
extern int process_stack_check(int slot,int sp);

int blackjack_sched_yield_prepare(int sp)
{
 int cur;int next;
 cur=process_current_slot();process_stack_check(cur,sp);process_set_saved_sp(cur,sp);
 if(process_state(cur)==1)process_set_state(cur,3);
 next=process_next_runnable(cur);if(next==0)next=cur;
 process_set_current_slot(next);process_set_memory_bank(next);
 return process_saved_sp(next);
}
int blackjack_sched_wait_prepare(int pid,int statusp,int sp)
{
 int cur;int child;int state;
 cur=process_current_slot();process_stack_check(cur,sp);child=process_find_pid(pid);
 if(child==0){t32_ram_word_write_raw(process_saved_r0_address(sp),-10);return sp;}
 if(process_parent_pid(child)!=process_pid(cur)){
  t32_ram_word_write_raw(process_saved_r0_address(sp),-10);return sp;
 }
 state=process_state(child);
 if(state==2){
  t32_ram_word_write_raw(statusp,process_exit_status(child));
  t32_ram_word_write_raw(process_saved_r0_address(sp),pid);
  process_reap_slot(child);return sp;
 }
 process_set_saved_sp(cur,sp);process_set_state(cur,4);
 process_set_wait(cur,pid,statusp);
 process_set_current_slot(child);process_set_memory_bank(child);
 return process_saved_sp(child);
}
int blackjack_sched_exit_prepare(int sp,int status)
{
 int cur;int ppid;int parent;int next;
 cur=process_current_slot();process_stack_check(cur,sp);process_set_saved_sp(cur,sp);
 process_set_exit_status(cur,status);blackjack_fd_release_all(cur);
 process_set_state(cur,2);
 ppid=process_parent_pid(cur);parent=process_find_pid(ppid);
 if(parent!=0){if(process_state(parent)==4){if(process_wait_pid(parent)==process_pid(cur)){
  process_set_memory_bank(parent);
  t32_ram_word_write_raw(process_wait_status_ptr(parent),status);
  t32_ram_word_write_raw(process_saved_r0_address(process_saved_sp(parent)),process_pid(cur));
  process_reap_slot(cur);process_set_state(parent,3);
  process_set_current_slot(parent);return process_saved_sp(parent);
 }}}
 next=process_next_runnable(cur);
 if(next==0){if(parent!=0)next=parent;else return 0;}
 process_set_current_slot(next);process_set_memory_bank(next);
 return process_saved_sp(next);
}

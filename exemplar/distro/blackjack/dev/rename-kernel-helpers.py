from pathlib import Path
import re
p=Path(__file__).resolve().parents[1]/"src"/"main.c"
s=p.read_text()
names={
"bj_current_slot":"process_current_slot",
"bj_pcb_base":"process_slot_address",
"bj_cwd_inode":"process_cwd_inode",
"bj_set_cwd_inode":"process_set_cwd_inode",
"bj_lookup_process_path":"process_lookup_path",
"bj_alloc_fd":"fd_allocate",
"bj_set_bank":"process_set_memory_bank",
"bj_stack_top":"process_stack_top",
"bj_args_base":"process_args_base",
"bj_find_pid":"process_find_pid",
"bj_next_runnable":"process_next_runnable",
"bj_reap_slot":"process_reap_slot",
"bj_saved_r0_addr":"process_saved_r0_address",
"bj_putdec":"process_print_decimal",
}
for old,new in names.items():
    s,count=re.subn(r"\b"+old+r"\b",new,s)
    print(old,"->",new,count)
p.write_text(s)

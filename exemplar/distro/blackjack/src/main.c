/* Blackjack/T32 kernel + GPT/EXT2 + external /bin/sh v0.0.31a. */
extern int puts(char *s);
extern int putchar(int ch);
extern int strcmp(char *a, char *b);
extern int strncmp(char *a, char *b, int count);
extern int t32_getchar(void);
extern int t32_halt(void);
extern int t32_rtc_epoch(void);
extern int t32_disk_read_raw(int device, int lba, int destination);
extern int t32_disk_write_raw(int device, int lba, int source);
extern int t32_ram_byte_raw(int address);
extern int t32_ram_word_raw(int address);
extern int t32_ram_word_write_raw(int address, int value);
extern int t32_ram_byte_write_raw(int address, int value);
extern int t32_exec_local(void);
extern int proc_coop_start(void);
extern int proc_foreground_start(void);
extern int proc_foreground_start_hi(void);

/* Phase 15 process table.
 * 8 fixed PCBs live at 0x2400, stride 160 bytes, ending below 0x2900.
 * PCB fields: pid, ppid, state, exit, pc, sp, status, control,
 * image_base, image_size, command[32], saved r0..r15.
 * 0x2900 holds next_pid; 0x2904 is the assembly trampoline's saved shell SP;
 * 0x2908 records the most recently loaded executable size.
 */


/* Process ABI functions are defined in kernel/process.c. */
extern int process_current_slot(void);
extern int process_slot_address(int slot);
extern int process_find_pid(int pid);
extern int process_next_runnable(int after);

int mem_u8(int address) { return t32_ram_byte_raw(address); }
int mem_u16(int address) { return mem_u8(address) + mem_u8(address + 1) * 256; }
int mem_u32(int address) { return t32_ram_word_raw(address); }
extern int process_args_base(int slot);


/* Sprint 18: per-process descriptor table. Eight descriptors per process
 * live at 0x2200, indexed by PCB slot. Descriptor kind 1 is the controlling
 * TTY. Regular EXT2 descriptors are deliberately deferred to the next sprint.
 */
int fd_address(int slot, int fd) { return 0x00002200 + slot * 32 + fd * 4; }
int fd_inode_address(int slot, int fd) { return 0x00005A00 + slot * 32 + fd * 4; }
/* GFD pool: 64 entries of 16 bytes at 0xE5000.  Regular files and
 * directories use the per-process offset word as a GFD index + 1.
 * The descriptor kind remains in 0x2200 for the assembly SVC ABI. */
int fd_gfd_slot_address(int slot,int fd){return 0x00005B00+slot*32+fd*4;}
int gfd_address(int id){return 0x000e5000+id*16;}
int gfd_allocate(int inode,int kind)
{
    int id;int a;id=0;
    while(id<64){a=gfd_address(id);if(mem_u32(a)==0){
        t32_ram_word_write_raw(a,1);
        t32_ram_word_write_raw(a+4,inode);
        t32_ram_word_write_raw(a+8,0);
        t32_ram_word_write_raw(a+12,kind);
        return id+1;
    }id=id+1;}
    return 0;
}
int gfd_acquire(int handle)
{
    int a;int n;if(handle<=0)return -9;if(handle>64)return -9;
    a=gfd_address(handle-1);n=mem_u32(a);if(n==0)return -9;
    t32_ram_word_write_raw(a,n+1);return 0;
}
int gfd_release(int handle)
{
    int a;int n;int kind;int object;int m;int count;if(handle<=0)return -9;if(handle>64)return -9;
    a=gfd_address(handle-1);n=mem_u32(a);if(n==0)return -9;
    t32_ram_word_write_raw(a,n-1);
    if(n==1){
        kind=mem_u32(a+12);object=mem_u32(a+4);
        if(kind==4){m=pipe_meta(object);count=mem_u32(m+16);if(count>0)t32_ram_word_write_raw(m+16,count-1);}
        if(kind==5){m=pipe_meta(object);count=mem_u32(m+20);if(count>0)t32_ram_word_write_raw(m+20,count-1);}
        if(kind==4){m=pipe_meta(object);if(mem_u32(m+16)==0){if(mem_u32(m+20)==0)t32_ram_word_write_raw(m,0);}}
        if(kind==5){m=pipe_meta(object);if(mem_u32(m+16)==0){if(mem_u32(m+20)==0)t32_ram_word_write_raw(m,0);}}
        t32_ram_word_write_raw(a+4,0);t32_ram_word_write_raw(a+8,0);t32_ram_word_write_raw(a+12,0);
    }
    return 0;
}
int fd_offset_address(int slot,int fd)
{
    int kind;int h;kind=mem_u32(fd_address(slot,fd));
    if(kind==2){h=mem_u32(fd_gfd_slot_address(slot,fd));if(h>0){if(h<=64)return gfd_address(h-1)+8;}}
    if(kind==3){h=mem_u32(fd_gfd_slot_address(slot,fd));if(h>0){if(h<=64)return gfd_address(h-1)+8;}}
    return fd_gfd_slot_address(slot,fd);
}
int pipe_meta(int p){return 0x000e3000+p*32;}
int pipe_data(int p){return 0x000e4000+p*1024;}
int blackjack_pipe_close(int slot,int fd)
{
    int kind;int p;int m;int n;
    kind=mem_u32(fd_address(slot,fd));
    if(kind!=4){if(kind!=5)return 0;}
    p=mem_u32(fd_inode_address(slot,fd));m=pipe_meta(p);
    if(kind==4){n=mem_u32(m+16);if(n>0)t32_ram_word_write_raw(m+16,n-1);}
    if(kind==5){n=mem_u32(m+20);if(n>0)t32_ram_word_write_raw(m+20,n-1);}
    if(mem_u32(m+16)==0){if(mem_u32(m+20)==0)t32_ram_word_write_raw(m,0);}
    return 0;
}
int blackjack_fd_close_slot(int slot,int fd)
{
    if(fd<0)return -9;if(fd>=8)return -9;
    if(mem_u32(fd_address(slot,fd))==0)return -9;
    if(mem_u32(fd_gfd_slot_address(slot,fd))!=0)gfd_release(mem_u32(fd_gfd_slot_address(slot,fd)));
    t32_ram_word_write_raw(fd_address(slot,fd),0);
    t32_ram_word_write_raw(fd_inode_address(slot,fd),0);
    t32_ram_word_write_raw(fd_gfd_slot_address(slot,fd),0);
    return 0;
}
/* Cleanup must never install new TTY descriptors in a dead PCB. */
int blackjack_fd_release_all(int slot)
{
    int fd;fd=0;
    while(fd<8){blackjack_fd_close_slot(slot,fd);fd=fd+1;}
    return 0;
}
int blackjack_fd_tty_install(int slot,int fd)
{
    int h;h=gfd_allocate(0,1);if(h==0)return -23;
    t32_ram_word_write_raw(fd_inode_address(slot,fd),0);
    t32_ram_word_write_raw(fd_gfd_slot_address(slot,fd),h);
    t32_ram_word_write_raw(fd_address(slot,fd),1);
    return 0;
}
int blackjack_sys_open_tty(void)
{
    int slot;int fd;int h;slot=process_current_slot();fd=3;
    while(fd<8){if(mem_u32(fd_address(slot,fd))==0)break;fd=fd+1;}
    if(fd>=8)return -24;
    h=gfd_allocate(0,1);if(h==0)return -23;
    t32_ram_word_write_raw(fd_inode_address(slot,fd),0);
    t32_ram_word_write_raw(fd_gfd_slot_address(slot,fd),h);
    t32_ram_word_write_raw(fd_address(slot,fd),1);
    return fd;
}
int blackjack_fd_reset(int slot)
{
    blackjack_fd_release_all(slot);
    /* Standard streams are three independent TTY opens. */
    blackjack_fd_tty_install(slot,0);
    blackjack_fd_tty_install(slot,1);
    blackjack_fd_tty_install(slot,2);
    return 0;
}

int path_has_slash(int s)
{
    int i;
    i = 0;
    while (mem_u8(s + i) != 0) {
        if (mem_u8(s + i) == 47) return 1;
        i = i + 1;
    }
    return 0;
}

int cwd_init(void)
{
    t32_ram_byte_write_raw(0x00002C00, 47);
    t32_ram_byte_write_raw(0x00002C00 + 1, 0);
    return 0;
}

int path_pop(int out, int len)
{
    if (len <= 1) { t32_ram_byte_write_raw(out, 47); t32_ram_byte_write_raw(out + 1, 0); return 1; }
    len = len - 1;
    while (len > 0) {
        if (mem_u8(out + len) == 47) break;
        len = len - 1;
    }
    if (len == 0) len = 1;
    t32_ram_byte_write_raw(out + len, 0);
    return len;
}

int path_normalize(int input, int out)
{
    int i;
    int n;
    int clen;
    int j;
    char comp[64];

    if (mem_u8(input) == 47) {
        t32_ram_byte_write_raw(out, 47); t32_ram_byte_write_raw(out + 1, 0); n = 1; i = 1;
    } else {
        i = 0; n = 0;
        while (n < 127) {
            if (mem_u8(0x00002C00 + n) == 0) break;
            t32_ram_byte_write_raw(out + n, mem_u8(0x00002C00 + n)); n = n + 1;
        }
        t32_ram_byte_write_raw(out + n, 0);
    }

    while (mem_u8(input + i) != 0) {
        while (mem_u8(input + i) == 47) i = i + 1;
        if (mem_u8(input + i) == 0) break;
        clen = 0;
        while (mem_u8(input + i) != 0) {
            if (mem_u8(input + i) == 47) break;
            if (clen >= 63) return 1;
            comp[clen] = mem_u8(input + i); clen = clen + 1; i = i + 1;
        }
        comp[clen] = 0;
        if (clen == 1) {
            if (comp[0] == 46) {
                j = 0;
            } else {
                if (n > 1) { if (n >= 127) return 1; t32_ram_byte_write_raw(out + n, 47); n = n + 1; }
                j = 0; while (j < clen) { if (n >= 127) return 1; t32_ram_byte_write_raw(out + n, comp[j]); n=n+1; j=j+1; }
                t32_ram_byte_write_raw(out + n, 0);
            }
        } else if (clen == 2) {
            if (comp[0] == 46) {
                if (comp[1] == 46) n = path_pop(out, n);
                else {
                    if (n > 1) { if (n >= 127) return 1; t32_ram_byte_write_raw(out + n, 47); n=n+1; }
                    j=0; while (j<clen) { if (n>=127) return 1; t32_ram_byte_write_raw(out+n,comp[j]); n=n+1; j=j+1; }
                    t32_ram_byte_write_raw(out+n,0);
                }
            } else {
                if (n > 1) { if (n >= 127) return 1; t32_ram_byte_write_raw(out+n,47); n=n+1; }
                j=0; while (j<clen) { if (n>=127) return 1; t32_ram_byte_write_raw(out+n,comp[j]); n=n+1; j=j+1; }
                t32_ram_byte_write_raw(out+n,0);
            }
        } else {
            if (n > 1) { if (n >= 127) return 1; t32_ram_byte_write_raw(out+n,47); n=n+1; }
            j=0; while (j<clen) { if (n>=127) return 1; t32_ram_byte_write_raw(out+n,comp[j]); n=n+1; j=j+1; }
            t32_ram_byte_write_raw(out+n,0);
        }
    }
    if (n == 0) { t32_ram_byte_write_raw(out, 47); t32_ram_byte_write_raw(out + 1, 0); }
    return 0;
}

int cwd_set(int path)
{
    int i;
    i = 0;
    while (i < 128 - 1) {
        t32_ram_byte_write_raw(0x00002C00 + i, mem_u8(path + i));
        if (mem_u8(path + i) == 0) return 0;
        i = i + 1;
    }
    t32_ram_byte_write_raw(0x00002C00 + 128 - 1, 0);
    return 1;
}

/* EXT2 read-through block cache, 32 x 4096 = 128 KiB.
 * Guest RAM 0x000c0000..0x0011ffff: data; 0x000e0000.. metadata.
 * Direct mapped by block number, independent of the emulator sector cache.
 * Metadata: 32 slots of (block, valid); counters follow.
 * Cache data is never returned directly: scratch 0x3000 ABI is preserved.
 */
int fs_cache_base(void){return 0x000c0000;}
int fs_cache_meta(void){return 0x000e0000;}
int fs_cache_hits(void){return t32_ram_word_raw(0x000e0100);}
int fs_cache_misses(void){return t32_ram_word_raw(0x000e0104);}
int fs_cache_reset(void)
{
    int i;
    i=0;
    while(i<32){t32_ram_word_write_raw(fs_cache_meta()+i*8+4,0);i=i+1;}
    t32_ram_word_write_raw(0x000e0100,0);
    t32_ram_word_write_raw(0x000e0104,0);
    return 0;
}
int fs_cache_invalidate(int block)
{
    int slot;
    slot=block%32;
    if(slot<0)return 1;
    if(t32_ram_word_raw(fs_cache_meta()+slot*8)==block)
        t32_ram_word_write_raw(fs_cache_meta()+slot*8+4,0);
    return 0;
}
int fs_cache_copy(int source,int dest)
{
    int i;
    i=0;
    while(i<4096){
        t32_ram_word_write_raw(dest+i,t32_ram_word_raw(source+i));
        i=i+4;
    }
    return 0;
}
int fs_load_block(int block)
{
    int first_lba;
    int i;
    int slot;
    int addr;
    if(block<0)return 1;
    slot=block%32;
    addr=fs_cache_meta()+slot*8;
    if(t32_ram_word_raw(addr+4)!=0){
      if(t32_ram_word_raw(addr)==block){
        t32_ram_word_write_raw(0x000e0100,fs_cache_hits()+1);
        fs_cache_copy(fs_cache_base()+slot*4096,0x00003000);
        return 0;
      }
    }
    t32_ram_word_write_raw(0x000e0104,fs_cache_misses()+1);
    /* Invalidate before I/O; never serve a partially loaded block. */
    t32_ram_word_write_raw(addr+4,0);
    first_lba=t32_ram_word_raw(0x00002E00)+block*8;
    i=0;
    while(i<8){
        if(t32_disk_read_raw(0,first_lba+i,0x00003000+i*512)!=0)return 1;
        i=i+1;
    }
    fs_cache_copy(0x00003000,fs_cache_base()+slot*4096);
    t32_ram_word_write_raw(addr,block);
    t32_ram_word_write_raw(addr+4,1);
    return 0;
}

int fs_mount(void)
{
    int base;
    int log_block;
    int inode_size;

    if (t32_disk_read_raw(0, 1, 0x00003000) != 0) return 1;
    if (mem_u32(0x00003000) != 0x20494645) return 1;
    if (mem_u32(0x00003000 + 4) != 0x54524150) return 1;

    if (t32_disk_read_raw(0, 2, 0x00003000) != 0) return 1;
    base = mem_u32(0x00003000 + 32);
    if (base <= 0) return 1;
    t32_ram_word_write_raw(0x00002E00, base);

    if (t32_disk_read_raw(0, base + 2, 0x00003000) != 0) return 1;
    if (mem_u16(0x00003000 + 56) != 0xEF53) return 1;
    log_block = mem_u32(0x00003000 + 24);
    if (log_block != 2) return 1;
    inode_size = mem_u16(0x00003000 + 88);
    if (inode_size == 0) inode_size = 128;
    if (inode_size < 128) return 1;

    t32_ram_word_write_raw(0x00002E04, 4096);
    t32_ram_word_write_raw(0x00002E08, mem_u32(0x00003000 + 40));
    t32_ram_word_write_raw(0x00002E0C, inode_size);
    t32_ram_word_write_raw(0x00002E10, 1);
    fs_cache_reset();
    fs_inode_cache_reset();
    return 0;
}

/* 32-entry inode metadata cache, 100-byte inode snapshots.
 * Separate from 128 KiB EXT2 block cache. Invalidated on inode writes.
 */
int fs_inode_cache_reset(void)
{
    int i;i=0;
    while(i<32){t32_ram_word_write_raw(0x000e2000+i*8+4,0);i=i+1;}
    return 0;
}
int fs_inode_cache_invalidate(int inode)
{
    int slot;slot=inode%32;
    if(slot<0)return 1;
    if(t32_ram_word_raw(0x000e2000+slot*8)==inode)
        t32_ram_word_write_raw(0x000e2000+slot*8+4,0);
    return 0;
}
int fs_inode_cache_copy(int source,int dest)
{
    int i;i=0;
    while(i<100){
        t32_ram_word_write_raw(dest+i,t32_ram_word_raw(source+i));
        i=i+4;
    }
    return 0;
}
int fs_load_inode(int inode)
{
    int n;
    int ipg;
    int group;
    int index;
    int desc_byte;
    int gdt_delta;
    int desc_off;
    int inode_table;
    int inode_byte;
    int inode_lba;
    int inode_off;
    int i;

    if (inode <= 0) return 1;
    if(t32_ram_word_raw(0x000e2000+(inode%32)*8+4)!=0){
      if(t32_ram_word_raw(0x000e2000+(inode%32)*8)==inode){
        fs_inode_cache_copy(0x000e1000+(inode%32)*100,0x00002D00);
        return 0;
      }
    }
    ipg = t32_ram_word_raw(0x00002E08);
    if (ipg <= 0) return 1;
    n = inode - 1;
    group = n / ipg;
    index = n - group * ipg;

    desc_byte = group * 32;
    gdt_delta = desc_byte / 4096;
    desc_off = desc_byte - gdt_delta * 4096;
    if (fs_load_block(t32_ram_word_raw(0x00002E10) + gdt_delta) != 0) return 1;
    inode_table = mem_u32(0x00003000 + desc_off + 8);
    if (inode_table <= 0) return 1;

    inode_byte = inode_table * 4096 + index * t32_ram_word_raw(0x00002E0C);
    inode_lba = t32_ram_word_raw(0x00002E00) + inode_byte / 512;
    inode_off = inode_byte - (inode_byte / 512) * 512;
    if (inode_off + 100 > 512) return 1;
    if (t32_disk_read_raw(0, inode_lba, 0x00003000) != 0) return 1;
    i = 0;
    while (i < 100) {
        t32_ram_byte_write_raw(0x00002D00 + i, mem_u8(0x00003000 + inode_off + i));
        i = i + 1;
    }
    fs_inode_cache_copy(0x00002D00,0x000e1000+(inode%32)*100);
    t32_ram_word_write_raw(0x000e2000+(inode%32)*8,inode);
    t32_ram_word_write_raw(0x000e2000+(inode%32)*8+4,1);
    return 0;
}

int fs_name_equal(int address, int name_len, int name)
{
    int i;
    i = 0;
    while (i < name_len) {
        if (mem_u8(name + i) == 0) return 0;
        if (mem_u8(address + i) != mem_u8(name + i)) return 0;
        i = i + 1;
    }
    if (mem_u8(name + i) != 0) return 0;
    return 1;
}

int fs_dir_lookup(int dir_inode, int name)
{
    int bi;
    int block;
    int off;
    int inode;
    int rec_len;
    int name_len;

    if (fs_load_inode(dir_inode) != 0) return 0;
    bi = 0;
    while (bi < 12) {
        block = mem_u32(0x00002D00 + 40 + bi * 4);
        if (block == 0) return 0;
        if (fs_load_block(block) != 0) return 0;
        off = 0;
        while (off + 8 <= 4096) {
            inode = mem_u32(0x00003000 + off);
            rec_len = mem_u16(0x00003000 + off + 4);
            name_len = mem_u8(0x00003000 + off + 6);
            if (rec_len < 8) return 0;
            if (off + rec_len > 4096) return 0;
            if (inode != 0) {
                if (name_len <= rec_len - 8) {
                    if (fs_name_equal(0x00003000 + off + 8, name_len, name)) return inode;
                }
            }
            off = off + rec_len;
        }
        bi = bi + 1;
    }
    return 0;
}

int fs_lookup_path(int path)
{
    int inode;
    int pos;
    int len;
    char component[64];

    if (mem_u8(path) != 47) return 0;
    inode = 2;
    pos = 1;
    if (mem_u8(path + pos) == 0) return inode;

    while (mem_u8(path + pos) != 0) {
        while (mem_u8(path + pos) == 47) pos = pos + 1;
        if (mem_u8(path + pos) == 0) return inode;
        len = 0;
        while (mem_u8(path + pos) != 0) {
            if (mem_u8(path + pos) == 47) break;
            if (len >= 63) return 0;
            component[len] = mem_u8(path + pos);
            len = len + 1;
            pos = pos + 1;
        }
        component[len] = 0;
        inode = fs_dir_lookup(inode, component);
        if (inode == 0) return 0;
    }
    return inode;
}

/* Sprint 29: resolve a pathname from an explicit directory inode.
 * Absolute names always start at EXT2 root inode 2. Relative names start at
 * the caller's per-process cwd inode. EXT2 . and .. entries provide traversal. */
int fs_lookup_at(int cwd_inode, int path)
{
    int inode; int pos; int len; char component[64];
    if (mem_u8(path) == 47) { inode = 2; pos = 1; }
    else { inode = cwd_inode; pos = 0; }
    if (inode <= 0) inode = 2;
    if (mem_u8(path + pos) == 0) return inode;
    while (mem_u8(path + pos) != 0) {
        while (mem_u8(path + pos) == 47) pos = pos + 1;
        if (mem_u8(path + pos) == 0) return inode;
        len = 0;
        while (mem_u8(path + pos) != 0) {
            if (mem_u8(path + pos) == 47) break;
            if (len >= 63) return 0;
            component[len] = mem_u8(path + pos); len = len + 1; pos = pos + 1;
        }
        component[len] = 0;
        inode = fs_dir_lookup(inode, component);
        if (inode == 0) return 0;
    }
    return inode;
}

int print_uint(int value)
{
    char digits[16];
    int n;
    int i;
    if (value == 0) { putchar(48); return 0; }
    n = 0;
    while (value > 0) {
        digits[n] = 48 + (value - (value / 10) * 10);
        value = value / 10;
        n = n + 1;
    }
    i = n;
    while (i > 0) { i = i - 1; putchar(digits[i]); }
    return 0;
}

int print_uint_width(int value, int width)
{
    int p;
    int digits;
    p = 10; digits = 1;
    while (value >= p) { digits = digits + 1; p = p * 10; }
    while (digits < width) { putchar(32); digits = digits + 1; }
    return print_uint(value);
}

int fs_print_name(int address, int name_len)
{
    int i;
    i = 0;
    while (i < name_len) { putchar(mem_u8(address + i)); i = i + 1; }
    return 0;
}

int fs_is_leap(int year)
{
    if ((year - (year / 400) * 400) == 0) return 1;
    if ((year - (year / 100) * 100) == 0) return 0;
    if ((year - (year / 4) * 4) == 0) return 1;
    return 0;
}

int fs_month_days(int year, int month)
{
    if (month == 2) { if (fs_is_leap(year)) return 29; return 28; }
    if (month == 4) return 30;
    if (month == 6) return 30;
    if (month == 9) return 30;
    if (month == 11) return 30;
    return 31;
}

int fs_print_2(int value)
{
    putchar(48 + value / 10);
    putchar(48 + value - (value / 10) * 10);
    return 0;
}

int fs_print_time(int stamp)
{
    int days;
    int rem;
    int year;
    int month;
    int md;
    int hour;
    int minute;
    days = stamp / 86400;
    rem = stamp - days * 86400;
    year = 1970;
    while (1) {
        if (fs_is_leap(year)) md = 366; else md = 365;
        if (days < md) break;
        days = days - md; year = year + 1;
    }
    month = 1;
    while (month <= 12) {
        md = fs_month_days(year, month);
        if (days < md) break;
        days = days - md; month = month + 1;
    }
    hour = rem / 3600;
    rem = rem - hour * 3600;
    minute = rem / 60;
    print_uint(year); putchar(45); fs_print_2(month); putchar(45); fs_print_2(days + 1);
    putchar(32); fs_print_2(hour); putchar(58); fs_print_2(minute);
    return 0;
}

int fs_print_mode(int mode)
{
    int type;
    int bit;
    type = mode / 4096;
    if (type == 4) putchar(100); else putchar(45);
    bit = 256; if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(114); else putchar(45);
    bit = 128; if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(119); else putchar(45);
    bit = 64;  if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(120); else putchar(45);
    bit = 32;  if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(114); else putchar(45);
    bit = 16;  if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(119); else putchar(45);
    bit = 8;   if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(120); else putchar(45);
    bit = 4;   if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(114); else putchar(45);
    bit = 2;   if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(119); else putchar(45);
    bit = 1;   if ((mode / bit - (mode / (bit * 2)) * 2) != 0) putchar(120); else putchar(45);
    return 0;
}

/* Resolve the tiny account database used by Phase 17.1.  The files are the
 * authority; numeric IDs are printed if a matching record is not present. */
int fs_lookup_account(int path, int wanted, int out)
{
    int inode;
    int remaining;
    int bi;
    int block;
    int i;
    int c;
    int field;
    int id;
    int n;
    int indirect;
    inode = fs_lookup_path(path);
    if (inode == 0) return 1;
    if (fs_load_inode(inode) != 0) return 1;
    remaining = mem_u32(0x00002D00 + 4);
    bi = 0; field = 0; id = 0; n = 0;
    while (remaining > 0) {
        if (bi < 12) block = mem_u32(0x00002D00 + 40 + bi * 4);
        else {
            indirect = mem_u32(0x00002D00 + 88); if (indirect == 0) return 1;
            if (fs_load_block(indirect) != 0) return 1;
            block = mem_u32(0x00003000 + (bi - 12) * 4);
        }
        if (fs_load_block(block) != 0) return 1;
        i = 0;
        while (i < 4096) {
            if (remaining == 0) break;
            c = mem_u8(0x00003000 + i);
            if (c == 10) {
                if (field >= 2) { if (id == wanted) { t32_ram_byte_write_raw(out+n,0); return 0; } }
                field=0; id=0; n=0;
            } else if (c == 58) {
                field = field + 1;
            } else {
                if (field == 0) { if (n < 30) { t32_ram_byte_write_raw(out+n,c); n=n+1; } }
                if (field == 2) { if (c >= 48) { if (c <= 57) id = id * 10 + c - 48; } }
            }
            i=i+1; remaining=remaining-1;
        }
        bi=bi+1;
    }
    return 1;
}

int print_cstr(int address)
{
    int i;i=0;while(mem_u8(address+i)!=0){putchar(mem_u8(address+i));i=i+1;}return 0;
}

int fs_print_owner(int uid)
{
    if (fs_lookup_account("/etc/passwd", uid, 0x00002A00) == 0) print_cstr(0x00002A00);
    else print_uint(uid);
    return 0;
}

int fs_print_group(int gid)
{
    if (fs_lookup_account("/etc/group", gid, 0x00002A20) == 0) print_cstr(0x00002A20);
    else print_uint(gid);
    return 0;
}

int fs_ls(int path, int show_all, int long_form)
{
    int dir_inode;
    int bi;
    int block;
    int off;
    int inode;
    int rec_len;
    int name_len;
    int i;

    dir_inode = fs_lookup_path(path);
    if (dir_inode == 0) { puts("ls: not found"); return 1; }
    if (fs_load_inode(dir_inode) != 0) { puts("ls: read error"); return 1; }
    if ((mem_u16(0x00002D00) / 16384) != 1) { puts("ls: not a directory"); return 1; }
    bi = 0;
    while (bi < 12) {
        if (fs_load_inode(dir_inode) != 0) return 1;
        block = mem_u32(0x00002D00 + 40 + bi * 4);
        if (block == 0) return 0;
        if (fs_load_block(block) != 0) return 1;
        off = 0;
        while (off + 8 <= 4096) {
            inode = mem_u32(0x00003000 + off);
            rec_len = mem_u16(0x00003000 + off + 4);
            name_len = mem_u8(0x00003000 + off + 6);
            if (rec_len < 8) return 1;
            if (off + rec_len > 4096) return 1;
            if (inode != 0) {
                if (show_all != 0) { t32_ram_word_write_raw(0x00002A98,1); } else { if (name_len == 0) t32_ram_word_write_raw(0x00002A98,1); else { if (mem_u8(0x00003000+off+8) != 46) t32_ram_word_write_raw(0x00002A98,1); else t32_ram_word_write_raw(0x00002A98,0); } }
                if (mem_u32(0x00002A98) != 0) {
                    i=0; while(i<name_len){t32_ram_byte_write_raw(0x00002A40+i,mem_u8(0x00003000+off+8+i));i=i+1;}
                    if (long_form != 0) {
                        if (fs_load_inode(inode) != 0) return 1;
                        /* Save metadata because passwd/group lookup reuses inode/block buffers. */
                        t32_ram_word_write_raw(0x00002A80,mem_u16(0x00002D00));
                        t32_ram_word_write_raw(0x00002A84,mem_u16(0x00002D00+2));
                        t32_ram_word_write_raw(0x00002A88,mem_u16(0x00002D00+24));
                        t32_ram_word_write_raw(0x00002A8C,mem_u32(0x00002D00+4));
                        t32_ram_word_write_raw(0x00002A90,mem_u32(0x00002D00+16));
                        t32_ram_word_write_raw(0x00002A94,mem_u16(0x00002D00+26));
                        fs_print_mode(mem_u32(0x00002A80)); putchar(32); print_uint_width(mem_u32(0x00002A94),2); putchar(32);
                        fs_print_owner(mem_u32(0x00002A84)); putchar(32); fs_print_group(mem_u32(0x00002A88)); putchar(32);
                        print_uint_width(mem_u32(0x00002A8C),10); putchar(32); fs_print_time(mem_u32(0x00002A90)); putchar(32);
                    }
                    fs_print_name(0x00002A40,name_len); putchar(10);
                    if (fs_load_block(block) != 0) return 1;
                }
            }
            off=off+rec_len;
        }
        bi=bi+1;
    }
    return 0;
}

int fs_store_block(int block)
{
    int first_lba;
    int i;
    first_lba=t32_ram_word_raw(0x00002E00)+block*8;
    fs_cache_invalidate(block);
    i=0;
    while(i<8){if(t32_disk_write_raw(0,first_lba+i,0x00003000+i*512)!=0)return 1;i=i+1;}
    return 0;
}

int fs_put_u16(int address, int value)
{
    t32_ram_byte_write_raw(address,value-(value/256)*256);
    t32_ram_byte_write_raw(address+1,value/256);
    return 0;
}

int fs_zero_block(void)
{
    int i; i=0; while(i<4096){t32_ram_byte_write_raw(0x00003000+i,0);i=i+1;} return 0;
}

int fs_bit_value(int bit)
{
    int v; int i; v=1;i=0;while(i<bit){v=v*2;i=i+1;}return v;
}

int fs_alloc_from_bitmap(int bitmap_block, int start, int count)
{
    int n; int byte_index; int bit; int value; int mask;
    if(fs_load_block(bitmap_block)!=0)return 0;
    n=start;
    while(n<count){
        byte_index=n/8; bit=n-byte_index*8; value=mem_u8(0x00003000+byte_index); mask=fs_bit_value(bit);
        if((value/mask-(value/(mask*2))*2)==0){
            t32_ram_byte_write_raw(0x00003000+byte_index,value+mask);
            if(fs_store_block(bitmap_block)!=0)return 0;
            return n;
        }
        n=n+1;
    }
    return 0;
}

int fs_adjust_counts(int inode_delta, int block_delta, int dir_delta)
{
    int v;
    /* Primary superblock lives 1024 bytes from the partition start. */
    if(t32_disk_read_raw(0,t32_ram_word_raw(0x00002E00)+2,0x00003000)!=0)return 1;
    v=mem_u32(0x00003000+12);t32_ram_word_write_raw(0x00003000+12,v+block_delta);
    v=mem_u32(0x00003000+16);t32_ram_word_write_raw(0x00003000+16,v+inode_delta);
    fs_cache_invalidate(0);
    if(t32_disk_write_raw(0,t32_ram_word_raw(0x00002E00)+2,0x00003000)!=0)return 1;
    if(fs_load_block(1)!=0)return 1;
    v=mem_u16(0x00003000+12);fs_put_u16(0x00003000+12,v+block_delta);
    v=mem_u16(0x00003000+14);fs_put_u16(0x00003000+14,v+inode_delta);
    v=mem_u16(0x00003000+16);fs_put_u16(0x00003000+16,v+dir_delta);
    return fs_store_block(1);
}

int fs_alloc_inode(void)
{
    int bitmap; int first; int count; int bit;
    if(fs_load_block(1)!=0)return 0; bitmap=mem_u32(0x00003000+4);
    if(t32_disk_read_raw(0,t32_ram_word_raw(0x00002E00)+2,0x00003000)!=0)return 0;
    first=mem_u32(0x00003000+84);count=mem_u32(0x00003000+0);
    bit=fs_alloc_from_bitmap(bitmap,first-1,count);
    if(bit==0)return 0; if(fs_adjust_counts(-1,0,1)!=0)return 0; return bit+1;
}

int fs_alloc_block(void)
{
    int bitmap; int count; int bit;
    if(fs_load_block(1)!=0)return 0; bitmap=mem_u32(0x00003000+0);
    if(t32_disk_read_raw(0,t32_ram_word_raw(0x00002E00)+2,0x00003000)!=0)return 0;
    count=mem_u32(0x00003000+4); bit=fs_alloc_from_bitmap(bitmap,1,count);
    if(bit==0)return 0; if(fs_adjust_counts(0,-1,0)!=0)return 0; return bit;
}

int fs_store_inode_copy(int inode)
{
    int ipg; int index; int inode_table; int inode_byte; int lba; int off; int i;
    ipg=t32_ram_word_raw(0x00002E08); index=inode-1;
    if(index>=ipg)return 1; /* Phase 17.1 mutation is deliberately group-0 only. */
    if(fs_load_block(1)!=0)return 1; inode_table=mem_u32(0x00003000+8);
    inode_byte=inode_table*4096+index*t32_ram_word_raw(0x00002E0C); lba=t32_ram_word_raw(0x00002E00)+inode_byte/512; off=inode_byte-(inode_byte/512)*512;
    if(t32_disk_read_raw(0,lba,0x00003000)!=0)return 1;
    i=0;while(i<100){t32_ram_byte_write_raw(0x00003000+off+i,mem_u8(0x00002D00+i));i=i+1;}
    fs_inode_cache_invalidate(inode);
    fs_cache_invalidate((lba-t32_ram_word_raw(0x00002E00))/8);
    return t32_disk_write_raw(0,lba,0x00003000);
}

int fs_init_dir_inode(int inode, int block, int now)
{
    int i;i=0;while(i<100){t32_ram_byte_write_raw(0x00002D00+i,0);i=i+1;}
    fs_put_u16(0x00002D00,16877); fs_put_u16(0x00002D00+2,0);
    t32_ram_word_write_raw(0x00002D00+4,4096);t32_ram_word_write_raw(0x00002D00+8,now);t32_ram_word_write_raw(0x00002D00+12,now);t32_ram_word_write_raw(0x00002D00+16,now);
    fs_put_u16(0x00002D00+24,0);fs_put_u16(0x00002D00+26,2);t32_ram_word_write_raw(0x00002D00+28,8);t32_ram_word_write_raw(0x00002D00+40,block);
    return fs_store_inode_copy(inode);
}

int fs_init_dir_block(int block, int inode, int parent)
{
    fs_zero_block();
    t32_ram_word_write_raw(0x00003000,inode);fs_put_u16(0x00003000+4,12);t32_ram_byte_write_raw(0x00003000+6,1);t32_ram_byte_write_raw(0x00003000+7,2);t32_ram_byte_write_raw(0x00003000+8,46);
    t32_ram_word_write_raw(0x00003000+12,parent);fs_put_u16(0x00003000+16,4084);t32_ram_byte_write_raw(0x00003000+18,2);t32_ram_byte_write_raw(0x00003000+19,2);t32_ram_byte_write_raw(0x00003000+20,46);t32_ram_byte_write_raw(0x00003000+21,46);
    return fs_store_block(block);
}

int fs_dir_add(int parent, int child, int name, int name_len)
{
    int bi;int block;int off;int rec;int oldlen;int ideal;int need;int i;
    need=8+((name_len+3)/4)*4;bi=0;
    while(bi<12){
        if(fs_load_inode(parent)!=0)return 1;block=mem_u32(0x00002D00+40+bi*4);if(block==0)return 1;
        if(fs_load_block(block)!=0)return 1;off=0;
        while(off+8<=4096){rec=mem_u16(0x00003000+off+4);if(rec<8)return 1;oldlen=mem_u8(0x00003000+off+6);ideal=8+((oldlen+3)/4)*4;
            if(rec>=ideal+need){fs_put_u16(0x00003000+off+4,ideal);t32_ram_word_write_raw(0x00003000+off+ideal,child);fs_put_u16(0x00003000+off+ideal+4,rec-ideal);t32_ram_byte_write_raw(0x00003000+off+ideal+6,name_len);t32_ram_byte_write_raw(0x00003000+off+ideal+7,2);i=0;while(i<name_len){t32_ram_byte_write_raw(0x00003000+off+ideal+8+i,mem_u8(name+i));i=i+1;}if(fs_store_block(block)!=0)return 1;
                if(fs_load_inode(parent)!=0)return 1;fs_put_u16(0x00002D00+26,mem_u16(0x00002D00+26)+1);t32_ram_word_write_raw(0x00002D00+12,mem_u32(0x00002AB0));t32_ram_word_write_raw(0x00002D00+16,mem_u32(0x00002AB0));return fs_store_inode_copy(parent);}
            off=off+rec;
        }bi=bi+1;
    }return 1;
}

int fs_split_parent(int path, int parent_out, int name_out)
{
    int len;int cut;int i;len=0;while(mem_u8(path+len)!=0)len=len+1;if(len<=1)return 1;cut=len-1;while(cut>0){if(mem_u8(path+cut)==47)break;cut=cut-1;}if(cut==0){t32_ram_byte_write_raw(parent_out,47);t32_ram_byte_write_raw(parent_out+1,0);}else{i=0;while(i<cut){t32_ram_byte_write_raw(parent_out+i,mem_u8(path+i));i=i+1;}t32_ram_byte_write_raw(parent_out+i,0);}i=0;while(cut+1+i<len){t32_ram_byte_write_raw(name_out+i,mem_u8(path+cut+1+i));i=i+1;}t32_ram_byte_write_raw(name_out+i,0);return i;
}

int fs_mkdir(int path)
{
    int parent;int name_len;int inode;int block;int now;
    if(fs_lookup_path(path)!=0){puts("mkdir: exists");return 1;}
    name_len=fs_split_parent(path,0x00002AC0,0x00002B40);if(name_len<=0){puts("mkdir: invalid path");return 1;}
    parent=fs_lookup_path(0x00002AC0);if(parent==0){puts("mkdir: parent not found");return 1;}
    if(fs_load_inode(parent)!=0)return 1;if((mem_u16(0x00002D00)/16384)!=1){puts("mkdir: parent not directory");return 1;}
    inode=fs_alloc_inode();if(inode==0){puts("mkdir: no inode");return 1;}block=fs_alloc_block();if(block==0){puts("mkdir: no block");return 1;}now=t32_rtc_epoch();t32_ram_word_write_raw(0x00002AB0,now);
    if(fs_init_dir_inode(inode,block,now)!=0)return 1;if(fs_init_dir_block(block,inode,parent)!=0)return 1;if(fs_dir_add(parent,inode,0x00002B40,name_len)!=0)return 1;return 0;
}

int fs_clear_bitmap_bit(int bitmap_block, int bit)
{
    int byte_index; int bit_index; int value; int mask;
    if (fs_load_block(bitmap_block) != 0) return 1;
    byte_index=bit/8; bit_index=bit-byte_index*8; mask=fs_bit_value(bit_index); value=mem_u8(0x00003000+byte_index);
    if ((value/mask-(value/(mask*2))*2)==0) return 1;
    t32_ram_byte_write_raw(0x00003000+byte_index,value-mask);
    return fs_store_block(bitmap_block);
}

int fs_dir_is_empty(int inode)
{
    int block; int off; int child; int name_len; int rec;
    if(fs_load_inode(inode)!=0)return 0;
    block=mem_u32(0x00002D00+40); if(block==0)return 0;
    if(fs_load_block(block)!=0)return 0; off=0;
    while(off+8<=4096){
        rec=mem_u16(0x00003000+off+4); if(rec<8)return 0; child=mem_u32(0x00003000+off); name_len=mem_u8(0x00003000+off+6);
        if(child!=0){
            if(name_len==1){if(mem_u8(0x00003000+off+8)!=46)return 0;}
            else if(name_len==2){if(mem_u8(0x00003000+off+8)!=46)return 0;if(mem_u8(0x00003000+off+9)!=46)return 0;}
            else return 0;
        }
        off=off+rec; if(off==4096)break;
    }
    return 1;
}

int fs_dir_remove_entry(int parent, int child, int name, int name_len)
{
    int bi; int block; int off; int prev; int rec; int inode; int nl; int i; int same;
    bi=0;
    while(bi<12){
        if(fs_load_inode(parent)!=0)return 1; block=mem_u32(0x00002D00+40+bi*4); if(block==0)return 1;
        if(fs_load_block(block)!=0)return 1; off=0; prev=-1;
        while(off+8<=4096){
            rec=mem_u16(0x00003000+off+4); if(rec<8)return 1; inode=mem_u32(0x00003000+off); nl=mem_u8(0x00003000+off+6); same=0;
            if(inode==child){if(nl==name_len){same=1;i=0;while(i<name_len){if(mem_u8(0x00003000+off+8+i)!=mem_u8(name+i))same=0;i=i+1;}}}
            if(same!=0){
                if(prev>=0)fs_put_u16(0x00003000+prev+4,mem_u16(0x00003000+prev+4)+rec);
                else t32_ram_word_write_raw(0x00003000+off,0);
                return fs_store_block(block);
            }
            prev=off; off=off+rec;
        }
        bi=bi+1;
    }
    return 1;
}

int fs_rmdir(int path)
{
    int inode; int parent; int name_len; int block; int inode_bitmap; int block_bitmap; int now; int i;
    if(mem_u8(path)==47){if(mem_u8(path+1)==0){puts("rmdir: cannot remove /");return 1;}}
    inode=fs_lookup_path(path); if(inode==0){puts("rmdir: not found");return 1;}
    if(fs_load_inode(inode)!=0)return 1; if((mem_u16(0x00002D00)/16384)!=1){puts("rmdir: not a directory");return 1;}
    block=mem_u32(0x00002D00+40); if(block==0)return 1;
    if(fs_dir_is_empty(inode)==0){puts("rmdir: directory not empty");return 1;}
    name_len=fs_split_parent(path,0x00002AC0,0x00002B40); if(name_len<=0)return 1; parent=fs_lookup_path(0x00002AC0); if(parent==0)return 1;
    if(fs_dir_remove_entry(parent,inode,0x00002B40,name_len)!=0)return 1;
    now=t32_rtc_epoch();
    if(fs_load_inode(parent)!=0)return 1; fs_put_u16(0x00002D00+26,mem_u16(0x00002D00+26)-1); t32_ram_word_write_raw(0x00002D00+12,now); t32_ram_word_write_raw(0x00002D00+16,now); if(fs_store_inode_copy(parent)!=0)return 1;
    if(fs_load_block(1)!=0)return 1; block_bitmap=mem_u32(0x00003000+0); inode_bitmap=mem_u32(0x00003000+4);
    if(fs_clear_bitmap_bit(block_bitmap,block)!=0)return 1; if(fs_clear_bitmap_bit(inode_bitmap,inode-1)!=0)return 1;
    i=0;while(i<100){t32_ram_byte_write_raw(0x00002D00+i,0);i=i+1;} if(fs_store_inode_copy(inode)!=0)return 1;
    return fs_adjust_counts(1,1,-1);
}


int fs_init_file_inode(int inode, int block, int size, int now)
{
    int i;
    i=0;while(i<100){t32_ram_byte_write_raw(0x00002D00+i,0);i=i+1;}
    fs_put_u16(0x00002D00,33188); /* 0100644 regular file */
    fs_put_u16(0x00002D00+2,0);
    t32_ram_word_write_raw(0x00002D00+4,size);
    t32_ram_word_write_raw(0x00002D00+8,now);
    t32_ram_word_write_raw(0x00002D00+12,now);
    t32_ram_word_write_raw(0x00002D00+16,now);
    fs_put_u16(0x00002D00+24,0);fs_put_u16(0x00002D00+26,1);
    t32_ram_word_write_raw(0x00002D00+28,8);
    t32_ram_word_write_raw(0x00002D00+40,block);
    return fs_store_inode_copy(inode);
}

int fs_dir_add_file(int parent, int child, int name, int name_len)
{
    int bi;int block;int off;int rec;int oldlen;int ideal;int need;int i;
    need=8+((name_len+3)/4)*4;bi=0;
    while(bi<12){
        if(fs_load_inode(parent)!=0)return 1;block=mem_u32(0x00002D00+40+bi*4);if(block==0)return 1;
        if(fs_load_block(block)!=0)return 1;off=0;
        while(off+8<=4096){rec=mem_u16(0x00003000+off+4);if(rec<8)return 1;oldlen=mem_u8(0x00003000+off+6);ideal=8+((oldlen+3)/4)*4;
            if(rec>=ideal+need){fs_put_u16(0x00003000+off+4,ideal);t32_ram_word_write_raw(0x00003000+off+ideal,child);fs_put_u16(0x00003000+off+ideal+4,rec-ideal);t32_ram_byte_write_raw(0x00003000+off+ideal+6,name_len);t32_ram_byte_write_raw(0x00003000+off+ideal+7,1);i=0;while(i<name_len){t32_ram_byte_write_raw(0x00003000+off+ideal+8+i,mem_u8(name+i));i=i+1;}if(fs_store_block(block)!=0)return 1;
                if(fs_load_inode(parent)!=0)return 1;t32_ram_word_write_raw(0x00002D00+12,t32_rtc_epoch());t32_ram_word_write_raw(0x00002D00+16,t32_rtc_epoch());return fs_store_inode_copy(parent);}
            off=off+rec;
        }bi=bi+1;
    }return 1;
}

int fs_write_small_file(int path, int source, int size)
{
    int inode;int block;int parent;int name_len;int now;int i;
    if(size<0)return 1;if(size>4096){puts("vi: file too large to save");return 1;}
    inode=fs_lookup_path(path);now=t32_rtc_epoch();
    if(inode==0){
        name_len=fs_split_parent(path,0x00002AC0,0x00002B40);if(name_len<=0)return 1;
        parent=fs_lookup_path(0x00002AC0);if(parent==0){puts("vi: parent not found");return 1;}
        if(fs_load_inode(parent)!=0)return 1;if((mem_u16(0x00002D00)/16384)!=1){puts("vi: parent not directory");return 1;}
        inode=fs_alloc_inode();if(inode==0){puts("vi: no inode");return 1;}block=fs_alloc_block();if(block==0){puts("vi: no block");return 1;}
        fs_zero_block();i=0;while(i<size){t32_ram_byte_write_raw(0x00003000+i,mem_u8(source+i));i=i+1;}if(fs_store_block(block)!=0)return 1;
        if(fs_init_file_inode(inode,block,size,now)!=0)return 1;if(fs_dir_add_file(parent,inode,0x00002B40,name_len)!=0)return 1;return 0;
    }
    if(fs_load_inode(inode)!=0)return 1;if((mem_u16(0x00002D00)/16384)==1){puts("vi: is a directory");return 1;}
    block=mem_u32(0x00002D00+40);if(block==0){block=fs_alloc_block();if(block==0)return 1;t32_ram_word_write_raw(0x00002D00+40,block);t32_ram_word_write_raw(0x00002D00+28,8);}
    fs_zero_block();i=0;while(i<size){t32_ram_byte_write_raw(0x00003000+i,mem_u8(source+i));i=i+1;}if(fs_store_block(block)!=0)return 1;
    if(fs_load_inode(inode)!=0)return 1;t32_ram_word_write_raw(0x00002D00+4,size);t32_ram_word_write_raw(0x00002D00+12,now);t32_ram_word_write_raw(0x00002D00+16,now);return fs_store_inode_copy(inode);
}

int fs_read_small_file(int path, int destination, int limit)
{
    int inode;int size;int block;int i;
    inode=fs_lookup_path(path);if(inode==0)return -1;if(fs_load_inode(inode)!=0)return -1;if((mem_u16(0x00002D00)/16384)==1)return -1;
    size=mem_u32(0x00002D00+4);if(size>=limit)return -2;block=mem_u32(0x00002D00+40);if(block==0){t32_ram_byte_write_raw(destination,0);return 0;}
    if(fs_load_block(block)!=0)return -1;i=0;while(i<size){t32_ram_byte_write_raw(destination+i,mem_u8(0x00003000+i));i=i+1;}t32_ram_byte_write_raw(destination+size,0);return size;
}



/* Sprint 19 filesystem syscall helpers. Negative results are small errno values:
 * -2 ENOENT, -9 EBADF, -17 EEXIST, -20 ENOTDIR, -21 EISDIR,
 * -22 EINVAL, -28 ENOSPC, -39 ENOTEMPTY. */
int process_cwd_inode(int slot){int n;n=mem_u32(process_slot_address(slot)+136);if(n==0)n=2;return n;}
int process_set_cwd_inode(int slot,int inode){t32_ram_word_write_raw(process_slot_address(slot)+136,inode);return 0;}
int process_lookup_path(int path){return fs_lookup_at(process_cwd_inode(process_current_slot()),path);}
int blackjack_sys_chdir(int path){int inode;inode=process_lookup_path(path);if(inode==0)return -2;if(fs_load_inode(inode)!=0)return -2;if((mem_u16(0x00002D00)/16384)!=1)return -20;process_set_cwd_inode(process_current_slot(),inode);return 0;}
int fd_allocate(int kind,int inode){int slot;int fd;int h;slot=process_current_slot();fd=3;while(fd<8){if(mem_u32(fd_address(slot,fd))==0)break;fd=fd+1;}if(fd>=8)return -24;h=gfd_allocate(inode,kind);if(h==0)return -23;t32_ram_word_write_raw(fd_inode_address(slot,fd),inode);t32_ram_word_write_raw(fd_gfd_slot_address(slot,fd),h);t32_ram_word_write_raw(fd_address(slot,fd),kind);return fd;}
/* Create an empty file relative to the calling process directory inode.
 * Do not use the kernel-global cwd text buffer: processes have independent cwd. */
int fs_create_empty_at(int cwd_inode,int path)
{
    int len;int cut;int i;int parent;int inode;int block;int name_len;int now;
    len=0;while(mem_u8(path+len)!=0){if(len>=126)return 1;len=len+1;}
    if(len==0)return 1;
    cut=len-1;while(cut>0){if(mem_u8(path+cut)==47)break;cut=cut-1;}
    if(mem_u8(path+cut)==47){
        if(cut==0){t32_ram_byte_write_raw(0x00002AC0,47);t32_ram_byte_write_raw(0x00002AC1,0);}
        else{i=0;while(i<cut){t32_ram_byte_write_raw(0x00002AC0+i,mem_u8(path+i));i=i+1;}t32_ram_byte_write_raw(0x00002AC0+i,0);}
        cut=cut+1;
    }else{t32_ram_byte_write_raw(0x00002AC0,46);t32_ram_byte_write_raw(0x00002AC1,0);cut=0;}
    name_len=len-cut;if(name_len<=0)return 1;if(name_len>63)return 1;
    i=0;while(i<name_len){t32_ram_byte_write_raw(0x00002B40+i,mem_u8(path+cut+i));i=i+1;}
    t32_ram_byte_write_raw(0x00002B40+i,0);
    parent=fs_lookup_at(cwd_inode,0x00002AC0);if(parent==0)return 1;
    if(fs_load_inode(parent)!=0)return 1;
    if((mem_u16(0x00002D00)/16384)!=1)return 1;
    inode=fs_alloc_inode();if(inode==0)return 1;
    block=fs_alloc_block();if(block==0)return 1;
    fs_zero_block();if(fs_store_block(block)!=0)return 1;
    now=t32_rtc_epoch();
    if(fs_init_file_inode(inode,block,0,now)!=0)return 1;
    if(fs_dir_add_file(parent,inode,0x00002B40,name_len)!=0)return 1;
    return 0;
}
int blackjack_sys_open(int path,int flags){char full[128];int inode;int mode;inode=process_lookup_path(path);if(inode==0){if(flags<64)return -2;if(fs_create_empty_at(process_cwd_inode(process_current_slot()),path)!=0)return -28;inode=process_lookup_path(path);if(inode==0)return -28;}if(fs_load_inode(inode)!=0)return -2;mode=mem_u16(0x00002D00)/16384;if(mode==1)return fd_allocate(3,inode);if(flags>=512){t32_ram_word_write_raw(0x00002D00+4,0);t32_ram_word_write_raw(0x00002D00+12,t32_rtc_epoch());t32_ram_word_write_raw(0x00002D00+16,t32_rtc_epoch());if(fs_store_inode_copy(inode)!=0)return -22;}return fd_allocate(2,inode);}
/* Pipe sprint 1: four fixed, bounded, nonblocking pipe objects.
 * Each endpoint owns one FD kind (4=reader,5=writer), with object index
 * stored in fd_inode_address. Ring data 0xE4000..0xE4FFF; metadata
 * 0xE3000..0xE30FF. Not yet inherited across spawn.
 */
int blackjack_sys_pipe(int pair)
{
    int slot;int a;int b;int p;int m;int readh;int writeh;
    slot=process_current_slot();a=3;
    while(a<8){if(mem_u32(fd_address(slot,a))==0)break;a=a+1;}
    if(a>=8)return -24;
    b=a+1;
    while(b<8){if(mem_u32(fd_address(slot,b))==0)break;b=b+1;}
    if(b>=8)return -24;
    p=0;
    while(p<4){if(mem_u32(pipe_meta(p))==0)break;p=p+1;}
    if(p>=4)return -24;
    readh=gfd_allocate(p,4);if(readh==0)return -23;
    writeh=gfd_allocate(p,5);if(writeh==0){gfd_release(readh);return -23;}
    m=pipe_meta(p);
    t32_ram_word_write_raw(m,1);
    t32_ram_word_write_raw(m+4,0);
    t32_ram_word_write_raw(m+8,0);
    t32_ram_word_write_raw(m+12,0);
    t32_ram_word_write_raw(m+16,1);
    t32_ram_word_write_raw(m+20,1);
    t32_ram_word_write_raw(fd_inode_address(slot,a),p);
    t32_ram_word_write_raw(fd_gfd_slot_address(slot,a),readh);
    t32_ram_word_write_raw(fd_address(slot,a),4);
    t32_ram_word_write_raw(fd_inode_address(slot,b),p);
    t32_ram_word_write_raw(fd_gfd_slot_address(slot,b),writeh);
    t32_ram_word_write_raw(fd_address(slot,b),5);
    t32_ram_word_write_raw(pair,a);
    t32_ram_word_write_raw(pair+4,b);
    return 0;
}
int blackjack_pipe_write_block(int fd,int src,int count)
{
 int slot;int m;int need;
 slot=process_current_slot();
 if(fd<0)return -9;if(fd>=8)return -9;
 if(mem_u32(fd_address(slot,fd))!=5)return -9;
 m=pipe_meta(mem_u32(fd_inode_address(slot,fd)));
 if(mem_u32(m+16)==0)return -32;
 need=count;if(need>1024)need=1;
 if(1024-mem_u32(m+12)<need)return -11;
 return blackjack_pipe_write(fd,src,count);
}
int blackjack_pipe_read(int fd,int dest,int count)
{
    int slot;int p;int m;int n;int take;int i;int pos;
    if(count<0)return -22;
    if(count==0)return 0;
    slot=process_current_slot();
    if(fd<0)return -9;if(fd>=8)return -9;
    if(mem_u32(fd_address(slot,fd))!=4)return -9;
    p=mem_u32(fd_inode_address(slot,fd));m=pipe_meta(p);
    n=mem_u32(m+12);
    if(n==0){if(mem_u32(m+20)==0)return 0;return -11;}
    take=count;if(take>n)take=n;
    pos=mem_u32(m+4);i=0;
    while(i<take){t32_ram_byte_write_raw(dest+i,mem_u8(pipe_data(p)+pos));pos=(pos+1)%1024;i=i+1;}
    t32_ram_word_write_raw(m+4,pos);
    t32_ram_word_write_raw(m+12,n-take);
    return take;
}
int blackjack_pipe_write(int fd,int src,int count)
{
    int slot;int p;int m;int n;int take;int i;int pos;
    if(count<0)return -22;
    if(count==0)return 0;
    slot=process_current_slot();
    if(fd<0)return -9;if(fd>=8)return -9;
    if(mem_u32(fd_address(slot,fd))!=5)return -9;
    p=mem_u32(fd_inode_address(slot,fd));m=pipe_meta(p);
    if(mem_u32(m+16)==0)return -32;
    n=mem_u32(m+12);
    if(n>=1024)return -11;
    take=count;if(take>1024-n)take=1024-n;
    pos=mem_u32(m+8);i=0;
    while(i<take){t32_ram_byte_write_raw(pipe_data(p)+pos,mem_u8(src+i));pos=(pos+1)%1024;i=i+1;}
    t32_ram_word_write_raw(m+8,pos);
    t32_ram_word_write_raw(m+12,n+take);
    return take;
}
int blackjack_sys_close(int fd){return blackjack_fd_close_slot(process_current_slot(),fd);}
int blackjack_sys_dup2(int oldfd,int newfd)
{
    int slot;int kind;int inode;int off;int m;int n;
    if(oldfd<0)return -9;if(oldfd>=8)return -9;if(newfd<0)return -9;if(newfd>=8)return -9;
    slot=process_current_slot();
    kind=mem_u32(fd_address(slot,oldfd));
    if(kind==0)return -9;
    if(oldfd==newfd)return newfd;
    inode=mem_u32(fd_inode_address(slot,oldfd));
    off=mem_u32(fd_gfd_slot_address(slot,oldfd));
    if(off!=0)gfd_acquire(off);
    blackjack_fd_close_slot(slot,newfd);
    t32_ram_word_write_raw(fd_address(slot,newfd),kind);
    t32_ram_word_write_raw(fd_inode_address(slot,newfd),inode);
    t32_ram_word_write_raw(fd_gfd_slot_address(slot,newfd),off);
    return newfd;
}
int blackjack_sys_read_file(int fd,int dest,int count){int slot;int kind;int inode;int off;int size;int total;int bi;int bo;int block;int indirect;int take;int i;if(count<0)return -22;slot=process_current_slot();if(fd<0)return -9;if(fd>=8)return -9;kind=mem_u32(fd_address(slot,fd));if(kind!=2)return -9;inode=mem_u32(fd_inode_address(slot,fd));off=mem_u32(fd_offset_address(slot,fd));if(fs_load_inode(inode)!=0)return -2;size=mem_u32(0x00002D00+4);if(off>=size)return 0;total=0;while(total<count){if(off>=size)break;bi=off/4096;bo=off-bi*4096;if(bi<12)block=mem_u32(0x00002D00+40+bi*4);else{indirect=mem_u32(0x00002D00+88);if(indirect==0)break;if(fs_load_block(indirect)!=0)return -22;block=mem_u32(0x00003000+(bi-12)*4);if(fs_load_inode(inode)!=0)return -22;}if(block==0)break;if(fs_load_block(block)!=0)return -22;take=4096-bo;if(take>count-total)take=count-total;if(take>size-off)take=size-off;i=0;while(i<take){t32_ram_byte_write_raw(dest+total+i,mem_u8(0x00003000+bo+i));i=i+1;}off=off+take;total=total+take;if(fs_load_inode(inode)!=0)return -22;}t32_ram_word_write_raw(fd_offset_address(slot,fd),off);return total;}
int blackjack_sys_write_file(int fd,int source,int count){int slot;int kind;int inode;int off;int total;int bi;int bo;int block;int take;int i;int size;if(count<0)return -22;slot=process_current_slot();if(fd<0)return -9;if(fd>=8)return -9;kind=mem_u32(fd_address(slot,fd));if(kind!=2)return -9;inode=mem_u32(fd_inode_address(slot,fd));off=mem_u32(fd_offset_address(slot,fd));total=0;while(total<count){bi=off/4096;if(bi>=12)break;bo=off-bi*4096;if(fs_load_inode(inode)!=0)return -22;block=mem_u32(0x00002D00+40+bi*4);if(block==0){block=fs_alloc_block();if(block==0)return total;if(fs_load_inode(inode)!=0)return -22;t32_ram_word_write_raw(0x00002D00+40+bi*4,block);t32_ram_word_write_raw(0x00002D00+28,mem_u32(0x00002D00+28)+8);if(fs_store_inode_copy(inode)!=0)return -22;fs_zero_block();}else{if(fs_load_block(block)!=0)return -22;}take=4096-bo;if(take>count-total)take=count-total;i=0;while(i<take){t32_ram_byte_write_raw(0x00003000+bo+i,mem_u8(source+total+i));i=i+1;}if(fs_store_block(block)!=0)return -22;off=off+take;total=total+take;}if(fs_load_inode(inode)!=0)return -22;size=mem_u32(0x00002D00+4);if(off>size)t32_ram_word_write_raw(0x00002D00+4,off);t32_ram_word_write_raw(0x00002D00+12,t32_rtc_epoch());t32_ram_word_write_raw(0x00002D00+16,t32_rtc_epoch());if(fs_store_inode_copy(inode)!=0)return -22;t32_ram_word_write_raw(fd_offset_address(slot,fd),off);return total;}
int blackjack_sys_mkdir(int path){char full[128];if(path_normalize(path,full)!=0)return -22;if(fs_lookup_path(full)!=0)return -17;if(fs_mkdir(full)!=0)return -28;return 0;}
int blackjack_sys_rmdir(int path){char full[128];int inode;if(path_normalize(path,full)!=0)return -22;inode=fs_lookup_path(full);if(inode==0)return -2;if(fs_load_inode(inode)!=0)return -2;if((mem_u16(0x00002D00)/16384)!=1)return -20;if(fs_dir_is_empty(inode)==0)return -39;if(fs_rmdir(full)!=0)return -22;return 0;}
int fs_unlink_file(int path){int inode;int parent;int name_len;int inode_bitmap;int block_bitmap;int block;int i;inode=fs_lookup_path(path);if(inode==0)return -2;if(fs_load_inode(inode)!=0)return -2;if((mem_u16(0x00002D00)/16384)==1)return -21;name_len=fs_split_parent(path,0x00002AC0,0x00002B40);if(name_len<=0)return -22;parent=fs_lookup_path(0x00002AC0);if(parent==0)return -2;if(fs_dir_remove_entry(parent,inode,0x00002B40,name_len)!=0)return -22;if(fs_load_inode(inode)!=0)return -22;if(fs_load_block(1)!=0)return -22;block_bitmap=mem_u32(0x00003000+0);inode_bitmap=mem_u32(0x00003000+4);if(fs_load_inode(inode)!=0)return -22;i=0;while(i<12){block=mem_u32(0x00002D00+40+i*4);if(block!=0){if(fs_clear_bitmap_bit(block_bitmap,block)!=0)return -22;if(fs_adjust_counts(0,1,0)!=0)return -22;}i=i+1;}if(fs_clear_bitmap_bit(inode_bitmap,inode-1)!=0)return -22;i=0;while(i<100){t32_ram_byte_write_raw(0x00002D00+i,0);i=i+1;}if(fs_store_inode_copy(inode)!=0)return -22;if(fs_adjust_counts(1,0,0)!=0)return -22;return 0;}
int blackjack_sys_unlink(int path){char full[128];if(path_normalize(path,full)!=0)return -22;return fs_unlink_file(full);}
int blackjack_sys_list(int path,int flags){char full[128];if(path_normalize(path,full)!=0)return -22;if(fs_lookup_path(full)==0)return -2;if(fs_load_inode(fs_lookup_path(full))!=0)return -2;if((mem_u16(0x00002D00)/16384)!=1)return -20;if(fs_ls(full,flags-(flags/2)*2,flags/2)!=0)return -22;return 0;}
int blackjack_sys_getdents(int fd,int dest,int limit){int slot;int kind;int inode;int pos;int bi;int bo;int block;int ent;int rec;int nl;int i;if(limit<76)return -22;if(fd<0)return -9;if(fd>=8)return -9;slot=process_current_slot();kind=mem_u32(fd_address(slot,fd));if(kind!=3)return -20;inode=mem_u32(fd_inode_address(slot,fd));pos=mem_u32(fd_offset_address(slot,fd));while(1){bi=pos/4096;if(bi>=12)return 0;bo=pos-bi*4096;if(fs_load_inode(inode)!=0)return -2;block=mem_u32(0x00002D00+40+bi*4);if(block==0)return 0;if(fs_load_block(block)!=0)return -22;if(bo+8>4096){pos=(bi+1)*4096;continue;}ent=mem_u32(0x00003000+bo);rec=mem_u16(0x00003000+bo+4);nl=mem_u8(0x00003000+bo+6);if(rec<8)return -22;if(bo+rec>4096)return -22;pos=pos+rec;t32_ram_word_write_raw(fd_offset_address(slot,fd),pos);if(ent==0)continue;if(nl>63)nl=63;t32_ram_word_write_raw(dest,ent);t32_ram_word_write_raw(dest+4,mem_u8(0x00003000+bo+7));t32_ram_word_write_raw(dest+8,nl);i=0;while(i<nl){t32_ram_byte_write_raw(dest+12+i,mem_u8(0x00003000+bo+8+i));i=i+1;}t32_ram_byte_write_raw(dest+12+nl,0);return 1;}return 0;}
int blackjack_sys_stat(int path,int dest){int inode;inode=process_lookup_path(path);if(inode==0)return -2;if(fs_load_inode(inode)!=0)return -2;t32_ram_word_write_raw(dest,inode);t32_ram_word_write_raw(dest+4,mem_u16(0x00002D00));t32_ram_word_write_raw(dest+8,mem_u16(0x00002D00+2));t32_ram_word_write_raw(dest+12,mem_u16(0x00002D00+24));t32_ram_word_write_raw(dest+16,mem_u32(0x00002D00+4));t32_ram_word_write_raw(dest+20,mem_u32(0x00002D00+16));t32_ram_word_write_raw(dest+24,mem_u16(0x00002D00+26));return 0;}
int blackjack_sys_getargs(int dest,int limit){int i;int src;if(limit<=0)return -22;src=process_args_base(process_current_slot());i=0;while(i+1<limit){t32_ram_byte_write_raw(dest+i,mem_u8(src+i));if(mem_u8(src+i)==0)return i;i=i+1;}t32_ram_byte_write_raw(dest+i,0);return i;}

int fs_cat(int path)
{
    int inode;
    int remaining;
    int bi;
    int block;
    int i;
    int indirect;

    inode = fs_lookup_path(path);
    if (inode == 0) { puts("cat: not found"); return 1; }
    if (fs_load_inode(inode) != 0) { puts("cat: read error"); return 1; }
    if ((mem_u16(0x00002D00) / 16384) == 1) { puts("cat: is a directory"); return 1; }
    remaining = mem_u32(0x00002D00 + 4);
    bi = 0;
    while (remaining > 0) {
        if (bi < 12) {
            block = mem_u32(0x00002D00 + 40 + bi * 4);
        } else {
            indirect = mem_u32(0x00002D00 + 88);
            if (indirect == 0) return 1;
            if (fs_load_block(indirect) != 0) return 1;
            block = mem_u32(0x00003000 + (bi - 12) * 4);
        }
        if (block == 0) return 1;
        if (fs_load_block(block) != 0) return 1;
        i = 0;
        while (i < 4096) {
            if (remaining == 0) break;
            putchar(mem_u8(0x00003000 + i));
            i = i + 1;
            remaining = remaining - 1;
        }
        bi = bi + 1;
    }
    return 0;
}


int fs_load_file(int path, int destination)
{
    int inode;
    int remaining;
    int bi;
    int block;
    int i;
    int indirect;
    int value;

    inode = fs_lookup_path(path);
    if (inode == 0) { return 1; }
    if (fs_load_inode(inode) != 0) { return 1; }
    if ((mem_u16(0x00002D00) / 16384) == 1) { return 1; }
    remaining = mem_u32(0x00002D00 + 4);
    if (remaining <= 0) { return 1; }
    t32_ram_word_write_raw(0x00002908, remaining);

    bi = 0;
    while (remaining > 0) {
        if (bi < 12) {
            block = mem_u32(0x00002D00 + 40 + bi * 4);
        } else {
            indirect = mem_u32(0x00002D00 + 88);
            if (indirect == 0) { return 1; }
            if (fs_load_block(indirect) != 0) { return 1; }
            block = mem_u32(0x00003000 + (bi - 12) * 4);
        }
        if (block == 0) { return 1; }
        if (fs_load_block(block) != 0) { return 1; }
        i = 0;
        while (i < 4096) {
            if (remaining == 0) break;
            value = mem_u8(0x00003000 + i);
            t32_ram_byte_write_raw(destination, value);
            destination = destination + 1;
            i = i + 1;
            remaining = remaining - 1;
        }
        bi = bi + 1;
    }
    return 0;
}

extern int proc_init(void);
extern int proc_spawn(int path);


/* Sprint 27: userspace spawn(path).  The long-lived caller (future /bin/sh)
 * occupies the high 0x70000 image region; children retain the normal 0x68000
 * application ABI.  Spawn creates slot 2 runnable and returns its PID. */
int process_set_memory_bank(int bank){t32_ram_word_write_raw(0x90007004,bank);return 0;}
int process_stack_top(int slot){if(slot<=1)return 0x0007FFFC;return 0x00080000+(slot-1)*8192-4;}
int process_stack_bottom(int slot){if(slot<=1)return 0x0007C000;return 0x00080000+(slot-2)*8192;}
int process_stack_arm(int slot){t32_ram_word_write_raw(process_stack_bottom(slot),0x53544B21);return 0;}
int process_stack_check(int slot,int sp)
{
 if(slot<1)return 0;if(slot>=8)return 0;
 if(sp>=process_stack_bottom(slot)){if(mem_u32(process_stack_bottom(slot))==0x53544B21)return 0;}
 puts("kernel panic: process stack overflow");puts("pid:");
 process_print_decimal(mem_u32(process_slot_address(slot)));puts("");
 t32_halt();return 1;
}
/* Per-process UID metadata: eight words at 0x5D00, away from the ARP cache
 * at 0x5C00..0x5C7F. Identity is not yet filesystem permission enforcement. */
int process_uid_address(int slot){return 0x00005D00+slot*4;}
int process_uid(int slot){return mem_u32(process_uid_address(slot));}
int process_set_uid(int slot,int uid){if(slot<1)return -22;if(slot>=8)return -22;if(uid<0)return -22;t32_ram_word_write_raw(process_uid_address(slot),uid);return 0;}
int blackjack_sys_getuid(void){return process_uid(process_current_slot());}
/* Only root may assign a child's identity. PID ownership is checked. */
int blackjack_sys_set_child_uid(int pid,int uid){int parent;int slot;int b;
 parent=process_current_slot();if(process_uid(parent)!=0)return -1;
 slot=process_find_pid(pid);if(slot==0)return -3;
 b=process_slot_address(slot);
 if(mem_u32(b+4)!=mem_u32(process_slot_address(parent)))return -1;
 if(uid!=0){if(uid!=53)return -22;}
 return process_set_uid(slot,uid);
}
int process_args_base(int slot){return 0x00006000+slot*256;}
extern int process_clear_slot(int slot);
extern int udp_reset_slot(int slot);
int process_reap_slot(int slot){blackjack_fd_release_all(slot);process_set_uid(slot,0);udp_reset_slot(slot);return process_clear_slot(slot);}
int process_saved_r0_address(int sp){return sp+52;}
extern int blackjack_sched_yield_prepare(int sp);
extern int blackjack_sched_wait_prepare(int pid,int statusp,int sp);
extern int blackjack_sched_exit_prepare(int sp,int status);





/* Inherit the parent's exact GFD handles. A child must NOT allocate
 * temporary TTY descriptors first: that leaks three GFDs per spawn.
 * Every inherited handle acquires one reference, sharing file offsets and
 * pipe endpoints with the parent. */
int blackjack_fd_inherit(int parent,int child)
{
    int fd;int kind;int p;int m;int n;
    fd=0;
    while(fd<8){
        kind=mem_u32(fd_address(parent,fd));
        t32_ram_word_write_raw(fd_address(child,fd),kind);
        t32_ram_word_write_raw(fd_inode_address(child,fd),mem_u32(fd_inode_address(parent,fd)));
        t32_ram_word_write_raw(fd_gfd_slot_address(child,fd),mem_u32(fd_gfd_slot_address(parent,fd)));
        if(mem_u32(fd_gfd_slot_address(parent,fd))!=0)gfd_acquire(mem_u32(fd_gfd_slot_address(parent,fd)));
        fd=fd+1;
    }
    return 0;
}
int blackjack_sys_spawn(int path,int args)
{
    int slot;int base;int sp;int i;int pid;int parent;int ab;
    parent=process_current_slot();
    process_stack_check(parent,&slot);
    slot=proc_spawn(0x00005700);if(slot==0)return -11;
    /* Arguments point into the parent user bank: copy before switching banks. */
    ab=process_args_base(slot);i=0;while(i<255){t32_ram_byte_write_raw(ab+i,mem_u8(args+i));if(mem_u8(args+i)==0)break;i=i+1;}t32_ram_byte_write_raw(ab+255,0);
    process_set_memory_bank(slot);
    if(fs_load_file(0x00005700,0x00068000)!=0){process_set_memory_bank(parent);process_reap_slot(slot);return -2;}
    process_set_uid(slot,process_uid(parent));process_set_cwd_inode(slot,process_cwd_inode(parent));blackjack_fd_release_all(slot);blackjack_fd_inherit(parent,slot);base=process_slot_address(slot);sp=process_stack_top(slot)-72;i=0;while(i<18){t32_ram_word_write_raw(sp+i*4,0);i=i+1;}t32_ram_word_write_raw(sp+68,0x00068000);t32_ram_word_write_raw(base+16,0x00068000);t32_ram_word_write_raw(base+20,sp);t32_ram_word_write_raw(base+32,0x00068000);t32_ram_word_write_raw(base+8,3);pid=mem_u32(base);process_set_memory_bank(parent);process_stack_arm(slot);return pid;
}

int blackjack_sys_kill_process(int pid,int sig){int slot;int b;int cur;if(sig!=9)return -22;slot=process_find_pid(pid);if(slot==0)return -3;cur=process_current_slot();if(slot==cur)return -22;b=process_slot_address(slot);if(mem_u32(b+4)!=mem_u32(process_slot_address(cur)))return -3;t32_ram_word_write_raw(b+12,137);blackjack_fd_release_all(slot);t32_ram_word_write_raw(b+8,2);return 0;}
int blackjack_sys_waitnohang(void){int cur;int mypid;int s;int b;int pid;cur=process_current_slot();mypid=mem_u32(process_slot_address(cur));s=1;while(s<8){b=process_slot_address(s);if(mem_u32(b+8)==2){if(mem_u32(b+4)==mypid){pid=mem_u32(b);process_reap_slot(s);return pid;}}s=s+1;}return 0;}
int process_print_decimal(int v){char b[12];int n;int i;n=0;if(v==0){putchar(48);return 0;}while(v>0){b[n]=48+v%10;n=n+1;v=v/10;}i=n;while(i>0){i=i-1;putchar(b[i]);}return 0;}
int blackjack_sys_ps(int aux){int s;int b;int uid;
 if(aux!=0)puts("USER PID PPID STAT COMMAND");else puts("PID PPID STATE COMMAND");
 s=1;while(s<8){b=process_slot_address(s);if(mem_u32(b+8)!=0){
 if(aux!=0){uid=process_uid(s);if(uid==0){putchar(114);putchar(111);putchar(111);putchar(116);}else if(uid==53){putchar(110);putchar(97);putchar(109);putchar(101);putchar(100);}else{process_print_decimal(uid);}putchar(32);}
 process_print_decimal(mem_u32(b));putchar(32);process_print_decimal(mem_u32(b+4));putchar(32);
 if(aux!=0){if(mem_u32(b+8)==3)putchar(82);else if(mem_u32(b+8)==2)putchar(90);else putchar(83);}else process_print_decimal(mem_u32(b+8));
 putchar(32);puts(b+40);}s=s+1;}return 0;}


/* Legacy in-kernel shell removed in Phase 22.  /bin/sh has owned the
 * interactive command path since 0.0.30; keeping the old shell here only
 * consumed kernel address space needed by networking. */

int main(void)
{
    int slot; int base; int status; int root;
    proc_init();
    slot=0;while(slot<8){t32_ram_word_write_raw(process_uid_address(slot),0);slot=slot+1;}
    puts("Blackjack 0.0.1 (build 0006)");
    puts("Command line: root=/dev/tda1 rw");
    if(fs_mount()!=0){puts("rootfs: mount failed");return 1;}
    puts("EXT2-fs (tda1): mounted filesystem read-write");
    if(t32_net_read32(0x90005000)==0x54334e31){puts("eth0: T3N1 at 0x90005000 detected");}
    process_set_memory_bank(1);
    if(fs_load_file("/bin/sh",0x00070000)!=0){puts("init: cannot execute /bin/sh");return 1;}
    slot=proc_spawn("/bin/sh");
    if(slot!=1){puts("init: cannot allocate shell process");return 1;}
    blackjack_fd_reset(slot);
    process_stack_arm(slot);
    root=fs_lookup_path("/root"); if(root==0)root=2; process_set_cwd_inode(slot,root);
    base=process_slot_address(slot);
    /* /bin/sh is the first real userspace process: PID 1, PPID 0. */
    t32_ram_word_write_raw(process_slot_address(0)+0,0);
    t32_ram_word_write_raw(process_slot_address(0)+8,0);
    t32_ram_word_write_raw(base+0,1);
    t32_ram_word_write_raw(base+4,0);
    t32_ram_word_write_raw(base+16,0x00070000);
    t32_ram_word_write_raw(base+32,0x00070000);
    proc_foreground_start_hi();
    status=mem_u32(base+12);
    return status;
}

/* Phase 22: tiny kernel-resident Ethernet/ARP/IPv4/ICMP stack.
 * T3N1 is eth0 today.  The state layout intentionally leaves room for an
 * interface table later; userspace never owns the wire protocol anymore. */
extern int t32_net_read32(int a);
extern int t32_net_write32(int a,int v);
extern int t32_net_read8(int a);
extern int t32_net_write8(int a,int v);

int net_bit(int v,int b){return (v/b)-(v/(b*2))*2;}
int net_ip_byte(int ip,int n){if(n==0)return ip/16777216;if(n==1)return (ip/65536)-(ip/16777216)*256;if(n==2)return (ip/256)-(ip/65536)*256;return ip-(ip/256)*256;}
int net_ip_from_rx(int o){return t32_net_read8(0x90005700+o)*16777216+t32_net_read8(0x90005700+o+1)*65536+t32_net_read8(0x90005700+o+2)*256+t32_net_read8(0x90005700+o+3);}
int net_mac_byte(int n){int l;int h;l=t32_net_read32(0x90005014);h=t32_net_read32(0x90005018);if(n==0)return l-(l/256)*256;if(n==1)return (l/256)-(l/65536)*256;if(n==2)return (l/65536)-(l/16777216)*256;if(n==3)return l/16777216;if(n==4)return h-(h/256)*256;return (h/256)-(h/65536)*256;}
int net_tx8(int o,int v){return t32_net_write8(0x90005100+o,v);}
int net_rx8(int o){return t32_net_read8(0x90005700+o);}
extern int netstat_increment(int index);
int net_send(int n){netstat_increment(1);t32_net_write32(0x9000500c,n);t32_net_write32(0x90005008,1);return 0;}
int net_ack(void){t32_net_write32(0x90005008,2);return 0;}
int net_checksum_tx(int o,int n){int s;int i;int w;s=0;i=0;while(i<n){w=t32_net_read8(0x90005100+o+i)*256;if(i+1<n)w=w+t32_net_read8(0x90005100+o+i+1);s=s+w;while(s>=65536)s=(s-65536)+1;i=i+2;}return 65535-s;}
int net_arp_learn(int ip,int mo){int slot;int free;int i;int base;slot=0;free=-1;while(slot<8){base=0x00005c00+slot*16;if(mem_u32(base)==0){if(free<0)free=slot;}else if(mem_u32(base+4)==ip){free=slot;break;}slot=slot+1;}if(free<0)free=0;base=0x00005c00+free*16;t32_ram_word_write_raw(base,1);t32_ram_word_write_raw(base+4,ip);i=0;while(i<6){t32_ram_byte_write_raw(base+8+i,net_rx8(mo+i));i=i+1;}return 0;}
int net_arp_find(int ip,int out){int slot;int i;int base;slot=0;while(slot<8){base=0x00005c00+slot*16;if(mem_u32(base)!=0){if(mem_u32(base+4)==ip){i=0;while(i<6){t32_ram_byte_write_raw(out+i,mem_u8(base+8+i));i=i+1;}return 1;}}slot=slot+1;}return 0;}
int net_write_ip_tx(int o,int ip){int i;i=0;while(i<4){net_tx8(o+i,net_ip_byte(ip,i));i=i+1;}return 0;}
int net_write_local_mac_tx(int o){int i;i=0;while(i<6){net_tx8(o+i,net_mac_byte(i));i=i+1;}return 0;}
int net_arp_request(int target){int i;int me;netstat_increment(4);me=mem_u32(0x00005b00);i=0;while(i<6){net_tx8(i,255);i=i+1;}net_write_local_mac_tx(6);net_tx8(12,8);net_tx8(13,6);net_tx8(14,0);net_tx8(15,1);net_tx8(16,8);net_tx8(17,0);net_tx8(18,6);net_tx8(19,4);net_tx8(20,0);net_tx8(21,1);net_write_local_mac_tx(22);net_write_ip_tx(28,me);i=0;while(i<6){net_tx8(32+i,0);i=i+1;}net_write_ip_tx(38,target);i=42;while(i<60){net_tx8(i,0);i=i+1;}return net_send(60);}
int net_arp_reply(int sender_ip){int i;int me;netstat_increment(4);me=mem_u32(0x00005b00);i=0;while(i<6){net_tx8(i,net_rx8(22+i));i=i+1;}net_write_local_mac_tx(6);net_tx8(12,8);net_tx8(13,6);net_tx8(14,0);net_tx8(15,1);net_tx8(16,8);net_tx8(17,0);net_tx8(18,6);net_tx8(19,4);net_tx8(20,0);net_tx8(21,2);net_write_local_mac_tx(22);net_write_ip_tx(28,me);i=0;while(i<6){net_tx8(32+i,net_rx8(22+i));i=i+1;}net_write_ip_tx(38,sender_ip);i=42;while(i<60){net_tx8(i,0);i=i+1;}return net_send(60);}
int net_icmp_reply(int iplen){int i;int iclen;int c;int me;int src;netstat_increment(10);me=mem_u32(0x00005b00);src=net_ip_from_rx(26);i=0;while(i<6){net_tx8(i,net_rx8(6+i));i=i+1;}net_write_local_mac_tx(6);net_tx8(12,8);net_tx8(13,0);i=14;while(i<34){net_tx8(i,net_rx8(i));i=i+1;}net_tx8(22,64);net_tx8(24,0);net_tx8(25,0);net_write_ip_tx(26,me);net_write_ip_tx(30,src);iclen=iplen-20;net_tx8(34,0);net_tx8(35,0);net_tx8(36,0);net_tx8(37,0);i=4;while(i<iclen){net_tx8(34+i,net_rx8(34+i));i=i+1;}c=net_checksum_tx(34,iclen);net_tx8(36,c/256);net_tx8(37,c-(c/256)*256);c=net_checksum_tx(14,20);net_tx8(24,c/256);net_tx8(25,c-(c/256)*256);i=14+iplen;while(i<60){net_tx8(i,0);i=i+1;}if(14+iplen<60)return net_send(60);return net_send(14+iplen);}
extern int udp_receive_ethernet(int frame_len);
extern int tcp_receive_ipv4(int frame_len);
int blackjack_net_poll(void){int st;int n;int et;int op;int sender;int target;int me;int iplen;int src;st=t32_net_read32(0x90005004);if(net_bit(st,4)==0)return 0;netstat_increment(0);n=t32_net_read32(0x90005010);if(n<14){netstat_increment(2);net_ack();return 0;}et=net_rx8(12)*256+net_rx8(13);me=mem_u32(0x00005b00);if(et==2054){netstat_increment(3);if(n>=42){op=net_rx8(20)*256+net_rx8(21);sender=net_ip_from_rx(28);target=net_ip_from_rx(38);net_arp_learn(sender,22);if(op==1){if(target==me){net_arp_reply(sender);}}}net_ack();return 1;}if(et==2048){if(n>=42){src=net_ip_from_rx(26);target=net_ip_from_rx(30);if(target==me){if(net_rx8(23)==17){udp_receive_ethernet(n);}if(net_rx8(23)==6){tcp_receive_ipv4(n);}if(net_rx8(23)==1){netstat_increment(9);if(net_rx8(34)==8){iplen=net_rx8(16)*256+net_rx8(17);net_icmp_reply(iplen);}else if(net_rx8(34)==0){t32_ram_word_write_raw(0x00005bf0,src);}}}}net_ack();return 1;}netstat_increment(2);net_ack();return 1;}
int net_icmp_request(int target,int mac){int i;int c;int me;netstat_increment(10);me=mem_u32(0x00005b00);i=0;while(i<6){net_tx8(i,mem_u8(mac+i));i=i+1;}net_write_local_mac_tx(6);net_tx8(12,8);net_tx8(13,0);net_tx8(14,0x45);net_tx8(15,0);net_tx8(16,0);net_tx8(17,32);net_tx8(18,0);net_tx8(19,1);net_tx8(20,0);net_tx8(21,0);net_tx8(22,64);net_tx8(23,1);net_tx8(24,0);net_tx8(25,0);net_write_ip_tx(26,me);net_write_ip_tx(30,target);c=net_checksum_tx(14,20);net_tx8(24,c/256);net_tx8(25,c-(c/256)*256);net_tx8(34,8);net_tx8(35,0);net_tx8(36,0);net_tx8(37,0);net_tx8(38,0x54);net_tx8(39,0x32);net_tx8(40,0);net_tx8(41,1);net_tx8(42,0x54);net_tx8(43,0x33);net_tx8(44,0x32);net_tx8(45,1);c=net_checksum_tx(34,12);net_tx8(36,c/256);net_tx8(37,c-(c/256)*256);i=46;while(i<60){net_tx8(i,0);i=i+1;}return net_send(60);}
int net_band(int a,int b){int bit;int place;int out;int abit;int bbit;bit=0;place=1;out=0;while(bit<32){abit=a-(a/2)*2;bbit=b-(b/2)*2;if(abit!=0){if(bbit!=0)out=out+place;}a=a/2;b=b/2;place=place*2;bit=bit+1;}return out;}
int net_same_subnet(int a,int b,int mask){return net_band(a,mask)==net_band(b,mask);}
/* Software loopback interface: 127/8 is local, never ARP or Ethernet. */
int blackjack_sys_ping(int target){int st;int now;int until;int found;int mac;int next;int mask;int gw;int me;if(target/16777216==127)return 0;me=mem_u32(0x00005b00);if(me!=0){if(target==me)return 0;}st=t32_net_read32(0x90005004);if(net_bit(st,2)==0)return -1;me=mem_u32(0x00005b00);if(me==0)return -1;mask=mem_u32(0x00005b04);next=target;if(net_same_subnet(target,me,mask)==0){gw=mem_u32(0x00005b08);if(gw==0)return -4;next=gw;}mac=0x00005bd0;found=net_arp_find(next,mac);if(found==0){net_arp_request(next);now=t32_net_read32(0x90003008);until=now+5;while(t32_net_read32(0x90003008)<until){blackjack_net_poll();if(net_arp_find(next,mac))break;}if(net_arp_find(next,mac)==0)return -2;}t32_ram_word_write_raw(0x00005bf0,0);net_icmp_request(target,mac);now=t32_net_read32(0x90003008);until=now+5;while(t32_net_read32(0x90003008)<until){blackjack_net_poll();if(mem_u32(0x00005bf0)==target)return 0;}return -3;}

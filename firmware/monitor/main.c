/* T32 MONITOR 0.0.5 - primitive interactive firmware monitor. */

extern int puts(char *s);
extern int putchar(int ch);
extern int strcmp(char *left, char *right);
extern int strncmp(char *left, char *right, int count);
extern int atoi(char *s);
extern int t32_getchar(void);
extern int t32_rtc_epoch(void);
extern int t32_run_file(int name);
extern int t32_disk_list(void);
extern int t32_disk_present_raw(int device);
extern int t32_disk_sector_count_raw(int device);
extern int t32_disk_read_raw(int device, int lba, int destination);
extern int t32_disk_buffer_byte_raw(int index);
extern int t32_ram_byte_raw(int address);
extern int t32_ram_word_raw(int address);
extern int t32_ram_word_write_raw(int address, int value);
extern int t32_ram_byte_write_raw(int address, int value);
extern int t32_call_40000(void);
extern int ext2_probe(int device);
extern int ext2_boot_probe(int device);
extern int ext2_load_boot_kernel(int device);

int mem_u8(int address) { return t32_ram_byte_raw(address); }
int mem_u16(int address)
{
    return mem_u8(address) + mem_u8(address + 1) * 256;
}
int mem_u32(int address)
{
    return mem_u16(address) + mem_u16(address + 2) * 65536;
}

int disk_read_at(int device, int byte_offset)
{
    return t32_disk_read_raw(device, byte_offset / 512, 0x00003000);
}

int super_u16(int device, int offset)
{
    if (disk_read_at(device, 1024 + offset) != 0) return -1;
    return mem_u16(0x00003000 + ((1024 + offset) % 512));
}

int super_u32(int device, int offset)
{
    if (disk_read_at(device, 1024 + offset) != 0) return -1;
    return mem_u32(0x00003000 + ((1024 + offset) % 512));
}

int load_block(int device, int block, int block_size)
{
    int sectors;
    int i;
    int first_lba;
    if (block_size < 1024) return 1;
    if (block_size > 4096) return 1;
    sectors = block_size / 512;
    first_lba = block * sectors;
    i = 0;
    while (i < sectors) {
        if (t32_disk_read_raw(device, first_lba + i, 0x00003000 + i * 512) != 0) return 1;
        i = i + 1;
    }
    return 0;
}

int name_equal(int address, int name_len, int name)
{
    int i = 0;
    while (i < name_len) {
        if (mem_u8(name + i) == 0) return 0;
        if (mem_u8(address + i) != mem_u8(name + i)) return 0;
        i = i + 1;
    }
    if (mem_u8(name + i) != 0) return 0;
    return 1;
}

int inode_first_block(int device, int inode)
{
    int group;
    int index;
    int inode_table;
    int inode_byte;
    int inode_lba;
    int inode_off;

    group = (inode - 1) / t32_ram_word_raw(0x00002E08);
    index = (inode - 1) - group * t32_ram_word_raw(0x00002E08);

    if (load_block(device, t32_ram_word_raw(0x00002E10), t32_ram_word_raw(0x00002E04)) != 0) return -1;
    inode_table = mem_u32(0x00003000 + group * 32 + 8);
    if (inode_table == 0) return -1;

    inode_byte = inode_table * t32_ram_word_raw(0x00002E04) + index * t32_ram_word_raw(0x00002E0C);
    inode_lba = inode_byte / 512;
    inode_off = inode_byte - inode_lba * 512;
    if (t32_disk_read_raw(device, inode_lba, 0x00003000) != 0) return -1;
    if (inode_off + 44 > 512) return -1;
    return mem_u32(0x00003000 + inode_off + 40);
}

int dir_lookup(int device, int dir_inode, int name)
{
    int block;
    int off;
    int inode;
    int rec_len;
    int name_len;

    block = inode_first_block(device, dir_inode);
    if (block <= 0) return 0;
    if (load_block(device, block, t32_ram_word_raw(0x00002E04)) != 0) return 0;

    off = 0;
    while (off + 8 <= t32_ram_word_raw(0x00002E04)) {
        inode = mem_u32(0x00003000 + off);
        rec_len = mem_u16(0x00003000 + off + 4);
        name_len = mem_u8(0x00003000 + off + 6);
        if (rec_len < 8) return 0;
        if (off + rec_len > t32_ram_word_raw(0x00002E04)) return 0;
        if (inode != 0) {
            if (name_equal(0x00003000 + off + 8, name_len, name)) return inode;
        }
        off = off + rec_len;
    }
    return 0;
}

int ext2_probe(int device)
{
    int magic;
    if (t32_disk_present_raw(device) == 0) return 0;
    magic = super_u16(device, 56);
    if (magic == 0xEF53) return 1;
    return 0;
}

int ext2_boot_probe(int device)
{
    int log_block_size;
    int block_size;
    int blocks_per_group;
    int inodes_per_group;
    int inode_size;
    int first_data_block;
    int gdt_block;
    int boot_inode;
    int kernel_inode;

    if (ext2_probe(device) == 0) {
        puts("EXT2: not detected");
        return 1;
    }

    log_block_size = super_u32(device, 24);
    blocks_per_group = super_u32(device, 32);
    inodes_per_group = super_u32(device, 40);
    first_data_block = super_u32(device, 20);
    inode_size = super_u16(device, 88);
    if (inode_size == 0) inode_size = 128;

    block_size = 1024;
    while (log_block_size > 0) {
        block_size = block_size * 2;
        log_block_size = log_block_size - 1;
    }

    puts("EXT2: OK");
    puts("superblock: OK");
    puts("block size:");
    print_uint(block_size); putchar(10);
    puts("blocks/group:");
    print_uint(blocks_per_group); putchar(10);
    puts("inodes/group:");
    print_uint(inodes_per_group); putchar(10);
    puts("inode size:");
    print_uint(inode_size); putchar(10);

    if (block_size > 4096) {
        puts("EXT2: block size unsupported by phase1");
        return 1;
    }

    if (block_size == 1024) gdt_block = 2;
    else gdt_block = first_data_block + 1;
    t32_ram_word_write_raw(0x00002E04, block_size);
    t32_ram_word_write_raw(0x00002E08, inodes_per_group);
    t32_ram_word_write_raw(0x00002E0C, inode_size);
    t32_ram_word_write_raw(0x00002E10, gdt_block);

    boot_inode = dir_lookup(device, 2, "boot");
    if (boot_inode == 0) {
        puts("root: OK");
        puts("/boot: NOT FOUND");
        return 2;
    }
    puts("root: OK");
    puts("/boot: FOUND");

    kernel_inode = dir_lookup(device, boot_inode, "kernel");
    if (kernel_inode == 0) {
        puts("/boot/kernel: NOT FOUND");
        return 3;
    }
    puts("/boot/kernel: FOUND");
    puts("boot path probe: PASS");
    return 0;
}


int inode_load_fields(int device, int inode, int destination)
{
    int group;
    int index;
    int inode_table;
    int inode_byte;
    int inode_lba;
    int inode_off;
    int i;

    group = (inode - 1) / t32_ram_word_raw(0x00002E08);
    index = (inode - 1) - group * t32_ram_word_raw(0x00002E08);
    if (load_block(device, t32_ram_word_raw(0x00002E10), t32_ram_word_raw(0x00002E04)) != 0) return 1;
    inode_table = mem_u32(0x00003000 + group * 32 + 8);
    if (inode_table == 0) return 1;
    inode_byte = inode_table * t32_ram_word_raw(0x00002E04) + index * t32_ram_word_raw(0x00002E0C);
    inode_lba = inode_byte / 512;
    inode_off = inode_byte - inode_lba * 512;
    if (t32_disk_read_raw(device, inode_lba, 0x00003000) != 0) return 1;
    if (inode_off + 100 > 512) return 1;
    i = 0;
    while (i < 100) {
        t32_ram_byte_write_raw(destination + i, mem_u8(0x00003000 + inode_off + i));
        i = i + 1;
    }
    return 0;
}

int ext2_prepare(int device)
{
    int log_block_size;
    int block_size;
    int inodes_per_group;
    int inode_size;
    int first_data_block;
    int gdt_block;
    if (ext2_probe(device) == 0) return 1;
    log_block_size = super_u32(device, 24);
    inodes_per_group = super_u32(device, 40);
    first_data_block = super_u32(device, 20);
    inode_size = super_u16(device, 88);
    if (inode_size == 0) inode_size = 128;
    block_size = 1024;
    while (log_block_size > 0) { block_size = block_size * 2; log_block_size = log_block_size - 1; }
    if (block_size > 4096) return 1;
    if (block_size == 1024) gdt_block = 2; else gdt_block = first_data_block + 1;
    t32_ram_word_write_raw(0x00002E04, block_size);
    t32_ram_word_write_raw(0x00002E08, inodes_per_group);
    t32_ram_word_write_raw(0x00002E0C, inode_size);
    t32_ram_word_write_raw(0x00002E10, gdt_block);
    return 0;
}

int ext2_load_boot_kernel(int device)
{
    int boot_inode;
    int kernel_inode;
    int size;
    int remaining;
    int block_size;
    int block_index;
    int block;
    int copy_count;
    int i;
    int destination;

    if (ext2_prepare(device) != 0) { puts("EXT2 load: init failed"); return 1; }
    boot_inode = dir_lookup(device, 2, "boot");
    if (boot_inode == 0) { puts("EXT2 load: /boot not found"); return 2; }
    kernel_inode = dir_lookup(device, boot_inode, "kernel");
    if (kernel_inode == 0) { puts("EXT2 load: /boot/kernel not found"); return 3; }
    if (inode_load_fields(device, kernel_inode, 0x00002D00) != 0) { puts("EXT2 load: inode read failed"); return 4; }
    size = mem_u32(0x00002D00 + 4);
    block_size = t32_ram_word_raw(0x00002E04);
    remaining = size;
    destination = 0x00040000;
    block_index = 0;
    puts("EXT2: /boot/kernel");
    puts("size:"); print_uint(size); putchar(10);
    puts("loading @ 0x00040000");
    while (remaining > 0) {
        if (block_index >= 12) { puts("EXT2 load: indirect blocks not yet supported"); return 5; }
        block = mem_u32(0x00002D00 + 40 + block_index * 4);
        if (block == 0) { puts("EXT2 load: sparse block unsupported"); return 6; }
        if (load_block(device, block, block_size) != 0) { puts("EXT2 load: block read failed"); return 7; }
        copy_count = block_size;
        if (remaining < copy_count) copy_count = remaining;
        i = 0;
        while (i < copy_count) {
            t32_ram_byte_write_raw(destination + i, mem_u8(0x00003000 + i));
            i = i + 1;
        }
        destination = destination + copy_count;
        remaining = remaining - copy_count;
        block_index = block_index + 1;
    }
    puts("load: OK");
    puts("jumping @ 0x00040000");
    t32_call_40000();
    puts("EXT2 kernel returned");
    return 0;
}

int print_prompt(void)
{
    putchar(116);
    putchar(51);
    putchar(50);
    putchar(62);
    putchar(32);
    return 0;
}

int print_uint(int value)
{
    char digits[11];
    int count = 0;
    int quotient;
    int digit;

    if (value == 0) {
        putchar(48);
        return 0;
    }

    while (value > 0) {
        quotient = value / 10;
        digit = value - quotient * 10;
        digits[count] = digit + 48;
        count = count + 1;
        value = quotient;
    }

    while (count > 0) {
        count = count - 1;
        putchar(digits[count]);
    }

    return 0;
}

int command_time(void)
{
    int epoch;

    epoch = t32_rtc_epoch();
    puts("RTC epoch:");
    print_uint(epoch);
    putchar(10);
    return 0;
}

int command_ls(void)
{
    int status;

    status = t32_disk_list();
    if (status == 3) {
        puts("SIMPLE-FLAT directory invalid");
    } else if (status != 0) {
        puts("Disk read failed");
    }
    return status;
}

int command_run(int line)
{
    int status;

    puts("Loading application at 0x00040000");
    status = t32_run_file(line);
    if (status == 0) {
        puts("Program returned 0");
    } else if (status == 2) {
        puts("File not found");
    } else if (status == 3) {
        puts("SIMPLE-FLAT directory invalid");
    } else {
        puts("Program load failed");
    }
    return status;
}


int print_hex_nibble(int value)
{
    if (value < 10) putchar(value + 48);
    else putchar(value - 10 + 65);
    return 0;
}

int print_hex_byte(int value)
{
    int high = value / 16;
    int low = value - high * 16;
    print_hex_nibble(high);
    print_hex_nibble(low);
    return 0;
}

int command_disk_probe(void)
{
    int d = 0;
    while (d < 2) {
        if (d == 0) puts("DISK0:");
        else puts("DISK1:");
        if (t32_disk_present_raw(d)) puts("PRESENT");
        else puts("NOT PRESENT");
        d = d + 1;
    }
    return 0;
}

int command_disk_type(int device)
{
    if (device < 0) { puts("usage: disk type N"); return 1; }
    if (device > 3) { puts("usage: disk type N"); return 1; }
    if (t32_disk_present_raw(device) == 0) { puts("NOT PRESENT"); return 1; }
    if (ext2_probe(device)) {
        puts("EXT2");
    } else {
        if (t32_disk_read_raw(device, 0, 0x00003000) != 0) { puts("UNKNOWN"); return 0; }
        if (t32_disk_buffer_byte_raw(0) != 83) { puts("UNKNOWN"); return 0; }
        if (t32_disk_buffer_byte_raw(1) != 70) { puts("UNKNOWN"); return 0; }
        if (t32_disk_buffer_byte_raw(2) != 76) { puts("UNKNOWN"); return 0; }
        if (t32_disk_buffer_byte_raw(3) != 84) { puts("UNKNOWN"); return 0; }
        puts("SIMPLE-FLAT");
    }
    return 0;
}

int command_disk_info(int device)
{
    if (device < 0) { puts("usage: disk info N"); return 1; }
    if (device > 3) { puts("usage: disk info N"); return 1; }
    if (t32_disk_present_raw(device) == 0) { puts("NOT PRESENT"); return 1; }
    puts("PRESENT");
    puts("sectors:");
    print_uint(t32_disk_sector_count_raw(device));
    putchar(10);
    puts("sector size:");
    print_uint(512);
    putchar(10);
    return 0;
}

int command_disk_read(int device, int lba)
{
    int i;
    int status;
    if (device < 0) { puts("usage: disk read N LBA"); return 1; }
    if (device > 3) { puts("usage: disk read N LBA"); return 1; }
    if (lba < 0) { puts("usage: disk read N LBA"); return 1; }
    status = t32_disk_read_raw(device, lba, 0x00003000);
    if (status != 0) { puts("Disk read failed"); return status; }
    puts("first 32 bytes:");
    i = 0;
    while (i < 32) {
        print_hex_byte(t32_disk_buffer_byte_raw(i));
        putchar(32);
        i = i + 1;
    }
    putchar(10);
    return 0;
}

int command_disk_line(int line)
{
    if (strncmp(line, "disk info ", 10) == 0) return command_disk_info(atoi(line + 10));
    if (strncmp(line, "disk type ", 10) == 0) return command_disk_type(atoi(line + 10));
    if (strncmp(line, "disk read ", 10) == 0) {
        if (t32_ram_byte_raw(line + 10) < 48) { puts("usage: disk read N LBA"); return 1; }
        if (t32_ram_byte_raw(line + 10) > 51) { puts("usage: disk read N LBA"); return 1; }
        if (t32_ram_byte_raw(line + 11) != 32) { puts("usage: disk read N LBA"); return 1; }
        return command_disk_read(t32_ram_byte_raw(line + 10) - 48, atoi(line + 12));
    }
    puts("usage: disk info|type|read ...");
    return 1;
}

int command_help(void)
{
    puts("help     show commands");
    puts("version  show monitor version");
    puts("bootinfo show boot handoff status");
    puts("mem      show current memory contract");
    puts("time     show RTC UTC epoch seconds");
    puts("ls       list files on boot disk");
    puts("run FILE load and run fixed-slot application");
    puts("disk     show DISK0/DISK1 presence");
    puts("disk info N     show raw disk geometry");
    puts("disk type N     classify SIMPLE-FLAT/EXT2");
    puts("ext2 info N     probe superblock and /boot/kernel");
    puts("ext2 boot N     load /boot/kernel at 0x00040000");
    puts("disk read N LBA read sector, show first 32 bytes");
    puts("halt     leave the monitor");
    return 0;
}

int main(void)
{
    char line[64];
    int done = 0;
    int length;
    int ch;

    puts("T32 MONITOR 0.0.5");
    puts("Type 'help' for commands.");

    while (done == 0) {
        print_prompt();
        length = 0;

        while (length < 63) {
            ch = t32_getchar();

            if (ch == 13) {
                putchar(10);
                break;
            } else if (ch == 10) {
                putchar(10);
                break;
            } else if (ch == 8) {
                if (length > 0) {
                    length = length - 1;
                    putchar(8);
                }
            } else if (ch == 127) {
                if (length > 0) {
                    length = length - 1;
                    putchar(8);
                }
            } else if (ch >= 32) {
                if (ch <= 126) {
                    line[length] = ch;
                    length = length + 1;
                    putchar(ch);
                }
            }
        }

        line[length] = 0;

        if (length == 0) {
            /* Blank line: simply reprompt. */
        } else if (strcmp(line, "help") == 0) {
            command_help();
        } else if (strcmp(line, "version") == 0) {
            puts("T32 MONITOR 0.0.5");
        } else if (strcmp(line, "time") == 0) {
            command_time();
        } else if (strcmp(line, "ls") == 0) {
            command_ls();
        } else if (strncmp(line, "run ", 4) == 0) {
            if (line[4] != 0) command_run(line);
            else puts("usage: run FILE");
        } else if (strcmp(line, "disk") == 0) {
            command_disk_probe();
        } else if (strncmp(line, "disk ", 5) == 0) {
            command_disk_line(line);
        } else if (strncmp(line, "ext2 info ", 10) == 0) {
            ext2_boot_probe(atoi(line + 10));
        } else if (strncmp(line, "ext2 boot ", 10) == 0) {
            ext2_load_boot_kernel(atoi(line + 10));
        } else if (strcmp(line, "bootinfo") == 0) {
            puts("Bootinfo v0.2 handoff OK");
        } else if (strcmp(line, "mem") == 0) {
            puts("Monitor load address 0x00020000");
            puts("Stage3 stack top    0x0000E000");
            puts("Application slot    0x00040000");
        } else if (strcmp(line, "halt") == 0) {
            done = 1;
        } else {
            puts("Unknown command");
        }
    }

    return 42;
}

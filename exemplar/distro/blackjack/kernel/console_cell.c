/* Cursor-independent, single-cell text framebuffer update.
 * ABI syscall 37: pointer to four int words [row, column, ASCII, VGA attribute].
 * Unlike TTY output, this writes no cursor, parser, or global color state.
 */
extern int t32_ram_word_raw(int address);
extern int t32_ram_byte_write_raw(int address,int value);
int blackjack_sys_console_cell(int args)
{
    int row;int col;int ch;int attr;int offset;
    row=t32_ram_word_raw(args);
    col=t32_ram_word_raw(args+4);
    ch=t32_ram_word_raw(args+8);
    attr=t32_ram_word_raw(args+12);
    if(row<1)return -22;
    if(row>25)return -22;
    if(col<1)return -22;
    if(col>80)return -22;
    if(ch<32)return -22;
    if(ch>126)return -22;
    if(attr<0)return -22;
    if(attr>255)return -22;
    offset=(row-1)*80+col-1;
    t32_ram_byte_write_raw(0x90008000+offset,attr);
    t32_ram_byte_write_raw(0x90000000+offset,ch);
    return 0;
}

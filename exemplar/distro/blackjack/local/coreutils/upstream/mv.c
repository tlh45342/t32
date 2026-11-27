/* Blackjack mv: same-filesystem rename(2), Linux i386 syscall 38. */
int write(int fd, char *buf, int count);
int rename(char *oldpath, char *newpath) {
    asm {
        mov ax, 38
        mov bx, [bp+4]
        mov cx, [bp+6]
        int 0x60
    }
    return;
}
int slen(char *s) { int n=0; while(s[n]) n=n+1; return n; }
void err(char *s) { write(2,s,slen(s)); }
int main(int argc, char **argv) {
    if(argc!=3) { err("usage: mv SOURCE DEST\r\n"); return 1; }
    if(rename(argv[1],argv[2])<0) {
        err("mv: cannot rename "); err(argv[1]); err(" to "); err(argv[2]); err("\r\n");
        return 1;
    }
    return 0;
}

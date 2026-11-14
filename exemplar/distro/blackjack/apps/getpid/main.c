/* Port of O:/local/oddball/getpid.c for Blackjack/T32. */
extern int blackjack_write(int fd, char *buffer, int length);
extern int blackjack_getpid(void);
int main(void) {
    int pid; int n; int i; char buf[16]; char out[16];
    pid=blackjack_getpid();
    if(pid<0)return 1;
    n=0;
    if(pid==0){buf[n]=48;n=n+1;}
    while(pid>0){buf[n]=48+pid%10;n=n+1;pid=pid/10;}
    i=0;
    while(n>0){n=n-1;out[i]=buf[n];i=i+1;}
    out[i]=10;i=i+1;
    if(blackjack_write(1,out,i)!=i)return 1;
    return 0;
}

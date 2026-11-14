extern int blackjack_write(int fd, char *buffer, int length);
extern int blackjack_read(int fd, char *buffer, int length);
extern int blackjack_open(char *path, int flags);
extern int blackjack_close(int fd);
int main(void)
{
    int fd; char ch[1]; char ok[19];
    ok[0]=116;ok[1]=116;ok[2]=121;ok[3]=114;ok[4]=101;ok[5]=97;ok[6]=100;ok[7]=58;ok[8]=32;
    ok[9]=80;ok[10]=65;ok[11]=83;ok[12]=83;ok[13]=10;ok[14]=0;
    fd=blackjack_open("/dev/tty",0); if(fd<3)return 1;
    if(blackjack_read(fd,ch,1)!=1)return 2;
    if(ch[0]!=90)return 3;
    if(blackjack_write(1,ok,14)!=14)return 4;
    if(blackjack_close(fd)!=0)return 5;
    return 0;
}

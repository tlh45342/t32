extern int blackjack_write(int fd, char *buffer, int length);
extern int blackjack_open(char *path, int flags);
extern int blackjack_close(int fd);
int main(void)
{
    int fd; char msg[25];
    msg[0]=102;msg[1]=100;msg[2]=116;msg[3]=101;msg[4]=115;msg[5]=116;msg[6]=58;msg[7]=32;
    msg[8]=47;msg[9]=100;msg[10]=101;msg[11]=118;msg[12]=47;msg[13]=116;msg[14]=116;msg[15]=121;
    msg[16]=32;msg[17]=80;msg[18]=65;msg[19]=83;msg[20]=83;msg[21]=10;msg[22]=0;
    fd=blackjack_open("/dev/tty",0); if(fd<3)return 1;
    if(blackjack_write(fd,msg,22)!=22)return 2;
    if(blackjack_close(fd)!=0)return 3;
    return 0;
}

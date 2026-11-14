extern int blackjack_pipe(int *fds);
extern int blackjack_dup2(int oldfd,int newfd);
extern int blackjack_read(int fd,char *buf,int count);
extern int blackjack_write(int fd,char *buf,int count);
extern int blackjack_close(int fd);
extern int blackjack_open(char *path,int flags);
int main(void)
{
 int f[2];char buf[8];char msg[8];int n;int a;int b;char x[4];char y[4];int tty[5];int i;
 msg[0]=68;msg[1]=85;msg[2]=80;msg[3]=50;
 if(blackjack_pipe(f)!=0)return 11;
 if(blackjack_dup2(f[1],1)!=1)return 12;
 if(blackjack_close(f[1])!=0)return 13;
 if(blackjack_write(1,msg,4)!=4)return 14;
 n=blackjack_read(f[0],buf,4);
 if(n!=4)return 15;
 if(buf[0]!=68)return 16;
 if(buf[1]!=85)return 17;
 if(buf[2]!=80)return 18;
 if(buf[3]!=50)return 19;
 if(blackjack_dup2(1,1)!=1)return 20;
 if(blackjack_dup2(7,1)!=-9)return 21;
 if(blackjack_close(1)!=0)return 22;
 if(blackjack_read(f[0],buf,1)!=0)return 23;
 if(blackjack_close(f[0])!=0)return 24;
 if(blackjack_dup2(2,1)!=1)return 25;
 /* Separate opens have independent offsets; dup2 shares an offset. */
 a=blackjack_open("/etc/motd",0);if(a<0)return 26;
 b=blackjack_open("/etc/motd",0);if(b<0)return 27;
 if(blackjack_read(a,x,1)!=1)return 28;
 if(blackjack_dup2(a,6)!=6)return 29;
 if(blackjack_read(6,x+1,1)!=1)return 30;
 if(blackjack_read(a,x+2,1)!=1)return 31;
 if(blackjack_read(b,y,3)!=3)return 32;
 if(x[0]!=y[0])return 33;
 if(x[1]!=y[1])return 34;
 if(x[2]!=y[2])return 35;
 blackjack_close(a);blackjack_close(b);blackjack_close(6);
 /* Both FDs reference the same GFD: replacing one must not free it. */
 a=blackjack_open("/etc/motd",0);if(a<0)return 36;
 if(blackjack_dup2(a,6)!=6)return 37;
 if(blackjack_dup2(a,6)!=6)return 38;
 if(blackjack_read(6,x,1)!=1)return 39;
 if(blackjack_close(a)!=0)return 40;
 if(blackjack_read(6,x+1,1)!=1)return 41;
 if(blackjack_close(6)!=0)return 42;
 /* Repeated pipe allocation exercises endpoint GFD teardown and reuse. */
 n=0;
 while(n<12){
  if(blackjack_pipe(f)!=0)return 43;
  if(blackjack_dup2(f[1],6)!=6)return 44;
  if(blackjack_close(f[1])!=0)return 45;
  if(blackjack_write(6,msg,1)!=1)return 46;
  if(blackjack_read(f[0],buf,1)!=1)return 47;
  if(blackjack_close(6)!=0)return 48;
  if(blackjack_read(f[0],buf,1)!=0)return 49;
  if(blackjack_close(f[0])!=0)return 50;
  n=n+1;
 }
 /* TTY opens participate in FD exhaustion, aliasing and reuse. */
 i=0;while(i<5){tty[i]=blackjack_open("/dev/tty",0);if(tty[i]<3)return 51;i=i+1;}
 if(blackjack_open("/dev/tty",0)!=-24)return 52;
 if(blackjack_dup2(tty[0],6)!=6)return 53;
 if(blackjack_close(tty[0])!=0)return 54;
 if(blackjack_write(6,"",0)!=0)return 55;
 i=1;while(i<5){if(blackjack_close(tty[i])!=0)return 56;i=i+1;}
 if(blackjack_open("/dev/console",0)<3)return 57;
 blackjack_close(3);
 blackjack_write(1,"PIPE DUP2 PASS\n",15);
 return 0;
}

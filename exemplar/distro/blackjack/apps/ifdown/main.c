/* Minimal ifdown.  Accepts eth0, -a, and --read-environment for the same
 * boot-script command shape as ifup. */
extern int blackjack_ioctl(int fd,int req,char*arg);extern int blackjack_poke(int p,int v);
int put(int p,int i,int v){return blackjack_poke(p+i,v);}int zero(int b){int i;i=0;while(i<32){put(b,i,0);i=i+1;}put(b,0,101);put(b,1,116);put(b,2,104);put(b,3,48);return 0;}
int main(void){char b[32];zero(b);blackjack_ioctl(0,0x8914,b);blackjack_ioctl(0,0x8916,b);blackjack_ioctl(0,0x891c,b);blackjack_ioctl(0,0x890b,b);return 0;}

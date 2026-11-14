/* Blackjack/T32 ntpd Stage 1: read config and report settings.
 * NTP networking and clock adjustment are not yet implemented.
 * Original conceptual sketch preserved in ntpd-original.c.
 */
extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_read(int fd,char *buf,int len);
extern int blackjack_open(char *path,int flags);
extern int blackjack_close(int fd);
extern int blackjack_getargs(char *buf,int len);
int main(void) {
    char args[128];
    char server[96];
    char buf[128];
    char line[128];
    char digits[12];
    char number[12];
    int poll;
    int fd;
    int n;
    int i;
    int j;
    int k;
    int v;
    int count;
    int mode;
    int pos;
    int value;
    poll=64;
    server[0]=112;
    server[1]=111;
    server[2]=111;
    server[3]=108;
    server[4]=46;
    server[5]=110;
    server[6]=116;
    server[7]=112;
    server[8]=46;
    server[9]=111;
    server[10]=114;
    server[11]=103;
    server[12]=0;
    blackjack_getargs(args,128);
    fd=blackjack_open("/etc/ntp.conf",0);
    if(fd>=0) {
        j=0;
        while(1) {
            n=blackjack_read(fd,buf,128);
            if(n<=0)break;
            i=0;
            while(i<n) {
                if(buf[i]==10) {
                    line[j]=0;
                    pos=0;
                    while(1){if(line[pos]!=32){if(line[pos]!=9)break;}pos=pos+1;}
                    mode=0;
                    value=1;
                    if(line[pos]!=115)value=0;
                    if(line[pos+1]!=101)value=0;
                    if(line[pos+2]!=114)value=0;
                    if(line[pos+3]!=118)value=0;
                    if(line[pos+4]!=101)value=0;
                    if(line[pos+5]!=114)value=0;
                    if(line[pos+6]!=32)value=0;
                    if(value==1){mode=1;pos=pos+7;}
                    value=1;
                    if(line[pos]!=112)value=0;
                    if(line[pos+1]!=111)value=0;
                    if(line[pos+2]!=111)value=0;
                    if(line[pos+3]!=108)value=0;
                    if(line[pos+4]!=32)value=0;
                    if(value==1){mode=1;pos=pos+5;}
                    value=1;
                    if(line[pos]!=112)value=0;
                    if(line[pos+1]!=111)value=0;
                    if(line[pos+2]!=108)value=0;
                    if(line[pos+3]!=108)value=0;
                    if(line[pos+4]!=32)value=0;
                    if(value==1){mode=2;pos=pos+5;}
                    if(mode==1) {
                        while(1){if(line[pos]!=32){if(line[pos]!=9)break;}pos=pos+1;}
                        k=0;
                        while(k<95) {
                            if(line[pos]==0)break;
                            if(line[pos]==32)break;
                            if(line[pos]==13)break;
                            server[k]=line[pos];k=k+1;pos=pos+1;
                        }
                        if(k>0)server[k]=0;
                    }
                    if(mode==2) {
                        while(1){if(line[pos]!=32){if(line[pos]!=9)break;}pos=pos+1;}
                        v=0;count=0;
                        while(count<6) {
                            if(line[pos]<48)break;
                            if(line[pos]>57)break;
                            v=v*10+line[pos]-48;pos=pos+1;count=count+1;
                        }
                        if(v>=16){if(v<=86400)poll=v;}
                    }
                    j=0;
                } else {
                    if(j<127){line[j]=buf[i];j=j+1;}
                }
                i=i+1;
            }
        }
        blackjack_close(fd);
    }
    i=0;
    while(args[i]!=0){if(args[i]==32)break;i=i+1;}
    while(args[i]==32)i=i+1;
    mode=1;
    if(args[i]!=45)mode=0;
    if(args[i+1]!=45)mode=0;
    if(args[i+2]!=99)mode=0;
    if(args[i+3]!=104)mode=0;
    if(args[i+4]!=101)mode=0;
    if(args[i+5]!=99)mode=0;
    if(args[i+6]!=107)mode=0;
    if(mode==1) {
        blackjack_write(1,"ntpd: server=",13);
        i=0;while(server[i]!=0)i=i+1;
        blackjack_write(1,server,i);
        blackjack_write(1," poll=",6);
        j=0;
        while(poll>0){digits[j]=48+poll%10;j=j+1;poll=poll/10;}
        k=0;while(j>0){j=j-1;number[k]=digits[j];k=k+1;}
        blackjack_write(1,number,k);
        blackjack_write(1,"s\n",2);
        return 0;
    }
    blackjack_write(2,"ntpd: transport not implemented; use --check\n",45);
    return 2;
}

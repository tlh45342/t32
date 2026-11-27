/* Blackjack tail: print the last ten lines of a file. */
int open(char *,int);int read(int,char *,int);int write(int,char *,int);int close(int);int bj_args(void);
char ring[16000];int lengths[100];
int out(char *s){int n=0;while(s[n])n++;return write(2,s,n);}
int main(void){char *p;char buf[128];int fd,n,i,j,k,slot,start,lines,idx;
 p=bj_args();if(!*p){out("usage: tail FILE\r\n");return 2;}
 fd=open(p,0);if(fd<0){out("tail: cannot open file\r\n");return 1;}
 slot=0;lines=0;
 while((n=read(fd,buf,128))>0){i=0;while(i<n){idx=slot*160+lengths[slot];if(lengths[slot]<160){ring[idx]=buf[i];lengths[slot]++;}if(buf[i]==10){slot=(slot+1)%10;lengths[slot]=0;lines++;}i++;}}
 close(fd);if(n<0){out("tail: read failed\r\n");return 1;}
 if(lines>=10)start=slot;else start=0;
 j=0;while(j<10){k=(start+j)%10;if(lengths[k]>0)write(1,ring+k*160,lengths[k]);j++;}
 return 0;
}

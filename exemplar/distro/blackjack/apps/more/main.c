extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_read(int fd,char *buf,int len);
extern int blackjack_open(char *path,int flags);
extern int blackjack_close(int fd);
extern int blackjack_getargs(char *buf,int len);
extern int blackjack_yield(void);
int main(void){char line[256];char path[192];char buf[128];char key[1];int plen;int fd;int n;int i;int j;int lines;int kfd;blackjack_getargs(line,256);i=0;while(line[i]!=0){if(line[i]==32)break;i=i+1;}while(line[i]==32)i=i+1;j=0;while(line[i]!=0){if(j>=191)break;path[j]=line[i];j=j+1;i=i+1;}path[j]=0;plen=j;if(plen==0){fd=0;}else{fd=blackjack_open(path,0);}if(fd<0){blackjack_write(2,"more: cannot open file\n",23);return 1;}kfd=0;if(fd==0){kfd=blackjack_open("/dev/tty",0);if(kfd<0)kfd=0;}lines=0;while(1){n=blackjack_read(fd,buf,128);if(n==-11){blackjack_yield();continue;}if(n<=0)break;i=0;while(i<n){blackjack_write(1,buf+i,1);if(buf[i]==10){lines=lines+1;if(lines>=22){blackjack_write(1,"--More--",8);blackjack_read(kfd,key,1);blackjack_write(1,"\r        \r",10);lines=0;}}i=i+1;}}if(fd!=0)blackjack_close(fd);if(kfd!=0)blackjack_close(kfd);return 0;}

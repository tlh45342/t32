/* Blackjack more: page text 23 lines at a time; Enter advances. */
int open(char *,int);int read(int,char *,int);int write(int,char *,int);int close(int);int bj_args(void);
int err(char *s){int n=0;while(s[n])n++;write(2,s,n);return 1;}
int main(void){char *path;char b[128];char key[1];int fd,n,i,lines;
 path=bj_args();if(!*path)return err("usage: more FILE\r\n");
 fd=open(path,0);if(fd<0)return err("more: cannot open file\r\n");
 lines=0;
 while((n=read(fd,b,128))>0){for(i=0;i<n;i++){write(1,b+i,1);if(b[i]==10){lines++;if(lines==23){write(1,"--More-- (Enter, q to quit) ",28);if(read(0,key,1)<=0){close(fd);return 0;}write(1,"\r                              \r",32);if(key[0]=='q'){close(fd);return 0;}lines=0;}}}}
 close(fd);if(n<0)return err("more: read error\r\n");return 0;
}

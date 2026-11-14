extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_read(int fd,char *buf,int len);
extern int blackjack_open(char *path,int flags);
extern int blackjack_close(int fd);
extern int blackjack_getargs(char *buf,int len);
extern int blackjack_mkdir(char *p);
int main(void){char line[256];char path[192];int n;int r;int i;int j;blackjack_getargs(line,256);i=0;while(line[i]!=0){if(line[i]==32)break;i=i+1;}while(line[i]==32)i=i+1;j=0;while(line[i]!=0){if(j>=191)break;path[j]=line[i];j=j+1;i=i+1;}path[j]=0;n=j;if(n==0){blackjack_write(2,"mkdir: missing operand\n",23);return 1;}r=blackjack_mkdir(path);if(r==0)return 0;if(r==-2)blackjack_write(2,"mkdir: No such file or directory\n",34);else if(r==-17)blackjack_write(2,"mkdir: File exists\n",19);else if(r==-39)blackjack_write(2,"rmdir: Directory not empty\n",27);else if(r==-21)blackjack_write(2,"rm: Is a directory\n",19);else blackjack_write(2,"mkdir: operation failed\n",24);return 1;}

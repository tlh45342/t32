extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_getargs(char *buf,int len);
int main(void){char line[256];int i;int start;int n;blackjack_getargs(line,256);i=0;while(line[i]!=0){if(line[i]==32)break;i=i+1;}while(line[i]==32)i=i+1;start=i;n=0;while(line[i]!=0){n=n+1;i=i+1;}if(n>0)blackjack_write(1,line+start,n);blackjack_write(1,"\n",1);return 0;}

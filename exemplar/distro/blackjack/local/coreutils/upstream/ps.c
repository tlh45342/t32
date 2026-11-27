int write(int fd,char *buf,int count);
int bj_process_get(int index,char *buf);

int slen(char *s){int n;n=0;while(s[n])n=n+1;return n;}
int puts1(char *s){return write(1,s,slen(s));}
int putu(int v){char d[1];if(v>=10)putu(v/10);d[0]=(v%10)+48;return write(1,d,1);}
int main(void){
 char p[20];
 int i;
 int pid;
 int ppid;
 int state;
 puts1("  PID  PPID S COMMAND\r\n");
 i=0;
 while(i<8){
  if(bj_process_get(i,p)!=0) return 0;
  pid=p[0]+p[1]*256;
  ppid=p[2]+p[3]*256;
  state=p[4]+p[5]*256;
  puts1("  "); putu(pid); puts1("    "); putu(ppid); puts1(" ");
  if(state==1) puts1("R ");
  else if(state==3) puts1("S ");
  else if(state==2) puts1("Z ");
  else puts1("? ");
  puts1(p+8); puts1("\r\n");
  i=i+1;
 }
 return 0;
}

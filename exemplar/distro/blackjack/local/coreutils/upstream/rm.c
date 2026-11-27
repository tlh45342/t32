/* Blackjack rm: Linux i386 unlink(2), regular files only. */
int write(int fd,char *buf,int count);
int unlink(char *path){asm {mov ax,10
mov bx,[bp+4]
int 0x60} return;}
int slen(char *s){int n=0;while(s[n])n=n+1;return n;}
void err(char *s){write(2,s,slen(s));}
int main(int argc,char **argv){
 int i=1,failed=0,force=0,rc;
 if(argc<2){err("usage: rm [-f] FILE...\r\n");return 1;}
 if(i<argc && argv[i][0]=='-' && argv[i][1]=='f' && argv[i][2]==0){force=1;i=i+1;}
 if(i>=argc)return force?0:1;
 while(i<argc){
  rc=unlink(argv[i]);
  if(rc<0 && !force){err("rm: cannot remove: ");err(argv[i]);err("\r\n");failed=1;}
  i=i+1;
 }
 return failed;
}

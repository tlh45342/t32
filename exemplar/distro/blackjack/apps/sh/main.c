extern int blackjack_write(int fd,int buf,int len);
extern int blackjack_read(int fd,int buf,int len);
extern int blackjack_spawn(int path,int args);
extern int blackjack_wait(int pid,int *status);
extern int blackjack_chdir(int path);
extern int blackjack_open(int path,int flags);
extern int blackjack_close(int fd);
extern int blackjack_peek(int addr);
extern int blackjack_poke(int addr,int value);
extern int blackjack_yield(void);
extern int blackjack_kill(int pid,int sig);
extern int blackjack_waitnohang(void);
extern int blackjack_ps(void);
extern int blackjack_ps_aux(void);
extern int blackjack_set_child_uid(int pid,int uid);
extern int blackjack_pipe(int fds);
extern int blackjack_dup2(int oldfd,int newfd);

int g(int p,int i){return blackjack_peek(p+i);} int put(int p,int i,int v){return blackjack_poke(p+i,v);}
int slen(int s){int n;n=0;while(g(s,n)!=0)n=n+1;return n;}
int seq(int a,int b){int i;i=0;while(g(a,i)!=0){if(g(b,i)==0)return 0;if(g(a,i)!=g(b,i))return 0;i=i+1;}return g(a,i)==g(b,i);}
int prefix(int a,int b){int i;i=0;while(g(b,i)!=0){if(g(a,i)!=g(b,i))return 0;i=i+1;}return 1;}
int out(int s){return blackjack_write(1,s,slen(s));}
int erase_one(void){char e[3];e[0]=8;e[1]=32;e[2]=8;blackjack_write(1,e,3);return 0;}
int copy(int d,int s,int lim){int i;i=0;while(g(s,i)!=0){if(i+1>=lim)break;put(d,i,g(s,i));i=i+1;}put(d,i,0);return i;}
int normalize(int in,int outp,int pwd){char tmp[128];int n;int i;int start;int seg[32];int sc;int len;n=0;if(g(in,0)==47){tmp[n]=47;n=n+1;i=1;}else{copy(tmp,pwd,128);n=slen(tmp);if(n==0){tmp[0]=47;n=1;}if(n>1){if(tmp[n-1]!=47){tmp[n]=47;n=n+1;}}i=0;}while(g(in,i)!=0){if(n>=126)break;tmp[n]=g(in,i);n=n+1;i=i+1;}tmp[n]=0;sc=0;i=0;if(tmp[0]==47)i=1;while(1){while(tmp[i]==47)i=i+1;if(tmp[i]==0)break;start=i;while(tmp[i]!=0){if(tmp[i]==47)break;i=i+1;}len=i-start;if(len==1){if(tmp[start]!=46){seg[sc]=start;sc=sc+1;}}else if(len==2){if(tmp[start]==46){if(tmp[start+1]==46){if(sc>0)sc=sc-1;}else{seg[sc]=start;sc=sc+1;}}else{seg[sc]=start;sc=sc+1;}}else{seg[sc]=start;sc=sc+1;}if(tmp[i]==0)break;}n=0;put(outp,n,47);n=n+1;i=0;while(i<sc){start=seg[i];while(tmp[start]!=0){if(tmp[start]==47)break;put(outp,n,tmp[start]);n=n+1;start=start+1;}if(i+1<sc){put(outp,n,47);n=n+1;}i=i+1;}put(outp,n,0);return 0;}

int env_used(void){return g(0x0007B800,0)+g(0x0007B800,1)*256;}
int env_set_used(int v){put(0x0007B800,0,v%256);put(0x0007B800,1,v/256);return 0;}
int env_match(int entry,int name,int nlen){int i;i=0;while(i<nlen){if(g(entry,i)!=g(name,i))return 0;i=i+1;}return g(entry,nlen)==61;}
int env_set_one(int a){int eq;int nlen;int used;int p;int oldend;int newlen;int tail;int i;eq=0;while(g(a,eq)!=0){if(g(a,eq)==61)break;eq=eq+1;}if(eq==0)return -1;if(g(a,eq)==0)return -1;nlen=eq;newlen=slen(a)+1;used=env_used();p=0;while(p<used){if(env_match(0x0007B804+p,a,nlen)){oldend=p;while(oldend<used){if(g(0x0007B804,oldend)==0)break;oldend=oldend+1;}oldend=oldend+1;tail=used-oldend;if(used-(oldend-p)+newlen>2044)return -1;if(newlen>oldend-p){i=tail;while(i>0){i=i-1;put(0x0007B804,p+newlen+i,g(0x0007B804,oldend+i));}}else{i=0;while(i<tail){put(0x0007B804,p+newlen+i,g(0x0007B804,oldend+i));i=i+1;}}i=0;while(i<newlen){put(0x0007B804,p+i,g(a,i));i=i+1;}env_set_used(used-(oldend-p)+newlen);return 0;}while(p<used){if(g(0x0007B804,p)==0)break;p=p+1;}p=p+1;}if(used+newlen>2044)return -1;i=0;while(i<newlen){put(0x0007B804,used+i,g(a,i));i=i+1;}env_set_used(used+newlen);return 0;}
int env_show_all2(void){int used;int p;used=env_used();p=0;while(p<used){out(0x0007B804+p);out("\n");while(p<used){if(g(0x0007B804,p)==0)break;p=p+1;}p=p+1;}return 0;}
int env_show_name2(int name){int nlen;int used;int p;int hit;int i;char c[2];nlen=slen(name);used=env_used();p=0;hit=-1;while(p<used){if(env_match(0x0007B804+p,name,nlen))hit=p;while(p<used){if(g(0x0007B804,p)==0)break;p=p+1;}p=p+1;}if(hit<0){out("show: variable not found\n");return 1;}i=nlen+1;while(g(0x0007B804+hit,i)!=0){c[0]=g(0x0007B804+hit,i);c[1]=0;out(c);i=i+1;}out("\n");return 0;}
int env_init2(void){env_set_used(0);env_set_one("PATH=/bin:/usr/bin:/usr/local/bin:/sbin:/usr/sbin");env_set_one("HOME=/root");env_set_one("PWD=/root");return 0;}


int env_find(int name){int nlen;int used;int p;nlen=slen(name);used=env_used();p=0;while(p<used){if(env_match(0x0007B804+p,name,nlen))return 0x0007B804+p+nlen+1;while(p<used){if(g(0x0007B804,p)==0)break;p=p+1;}p=p+1;}return 0;}
int profile_line(int line){int n;int eq;int i;n=slen(line);while(n>0){if(g(line,n-1)!=13){if(g(line,n-1)!=10)break;}put(line,n-1,0);n=n-1;}if(n==0)return 0;if(g(line,0)==35)return 0;eq=0;while(eq<n){if(g(line,eq)==61)break;eq=eq+1;}if(eq==0)return 0;if(eq>=n)return 0;if(g(line,eq+1)==34){i=eq+1;while(i<n){put(line,i,g(line,i+1));i=i+1;}n=n-1;if(n>eq+1){if(g(line,n-1)==34)put(line,n-1,0);}}return env_set_one(line);}
int load_profile(int path){char line[160];char c[2];int fd;int n;int len;fd=blackjack_open(path,0);if(fd<0)return -1;len=0;while(1){n=blackjack_read(fd,c,1);if(n<=0){if(len>0){line[len]=0;profile_line(line);}break;}if(c[0]==10){line[len]=0;profile_line(line);len=0;}else if(len<159){line[len]=c[0];len=len+1;}}blackjack_close(fd);return 0;}

int env_pwd(int pwd){char a[128];int i;a[0]=80;a[1]=87;a[2]=68;a[3]=61;i=0;while(g(pwd,i)!=0){if(i>=122)break;a[4+i]=g(pwd,i);i=i+1;}a[4+i]=0;return env_set_one(a);}

int env_show(int path,int pwd){out("PATH=");out(path);out("\nPWD=");out(pwd);out("\nHOME=/root\n");return 0;}
int parse_num(int s){int i;int v;int c;i=0;v=0;while(1){c=g(s,i);if(c<48)break;if(c>57)break;v=v*10+c-48;i=i+1;}return v;}
int print_pid(int v){char b[12];int n;int i;n=0;if(v==0){out("0");return 0;}while(v>0){b[n]=48+v%10;n=n+1;v=v/10;}i=n;while(i>0){i=i-1;blackjack_write(1,b+i,1);}return 0;}
int run_background(int line,int path,int pwd){char cmd[96];char candidate[160];int i;int j;int p;int pid;i=0;while(g(line,i)==32)i=i+1;j=0;while(g(line,i)!=0){if(g(line,i)==32)break;if(j>=95)break;cmd[j]=g(line,i);j=j+1;i=i+1;}cmd[j]=0;if(j==0)return 0;if(cmd[0]==47){normalize(cmd,candidate,pwd);pid=blackjack_spawn(candidate,line);}else if(cmd[0]==46){normalize(cmd,candidate,pwd);pid=blackjack_spawn(candidate,line);}else{p=0;pid=-2;while(1){j=0;while(g(path,p)!=0){if(g(path,p)==58)break;if(j>=150)break;candidate[j]=g(path,p);j=j+1;p=p+1;}if(j>0){if(candidate[j-1]!=47){candidate[j]=47;j=j+1;}}i=0;while(cmd[i]!=0){candidate[j]=cmd[i];j=j+1;i=i+1;}candidate[j]=0;pid=blackjack_spawn(candidate,line);if(pid>=0)break;if(g(path,p)==0)break;p=p+1;}}if(pid<0){out("command not found\n");return 127;}out("[");print_pid(pid);out("]\n");blackjack_yield();return 0;}
/* Root-only service launch helper: start child, then assign named UID before yield. */
int run_named_service(void){int pid;int status;
 pid=blackjack_spawn("/usr/sbin/named","/usr/sbin/named");
 if(pid<0){out("named: spawn failed\n");return 1;}
 if(blackjack_set_child_uid(pid,53)<0){blackjack_kill(pid,9);blackjack_wait(pid,&status);out("named: UID assignment failed\n");return 1;}
 out("named: started as UID 53\n");blackjack_yield();return 0;
}
int reap_background(void){while(blackjack_waitnohang()>0){}return 0;}
int spawn_external(int line,int path,int pwd){char cmd[96];char candidate[160];int i;int j;int p;int pid;i=0;while(g(line,i)==32)i=i+1;j=0;while(g(line,i)!=0){if(g(line,i)==32)break;if(j>=95)break;cmd[j]=g(line,i);j=j+1;i=i+1;}cmd[j]=0;if(j==0)return 0;if(cmd[0]==47){normalize(cmd,candidate,pwd);pid=blackjack_spawn(candidate,line);}else if(cmd[0]==46){normalize(cmd,candidate,pwd);pid=blackjack_spawn(candidate,line);}else{p=0;pid=-2;while(1){j=0;while(g(path,p)!=0){if(g(path,p)==58)break;if(j>=150)break;candidate[j]=g(path,p);j=j+1;p=p+1;}if(j>0){if(candidate[j-1]!=47){candidate[j]=47;j=j+1;}}i=0;while(cmd[i]!=0){if(j>=159)break;candidate[j]=cmd[i];j=j+1;i=i+1;}candidate[j]=0;pid=blackjack_spawn(candidate,line);if(pid>=0)break;if(g(path,p)==0)break;p=p+1;}}if(pid<0){out("command not found\n");return 127;}return pid;}
int run_external(int line,int path,int pwd){int pid;int status;pid=spawn_external(line,path,pwd);if(pid<0)return 127;status=1;if(blackjack_wait(pid,&status)<0)return 1;return status;}
int run_pipeline(int line,int path,int pwd){char left[256];char right[256];int i;int j;int k;int fds[2];int saved;int a;int b;int status;int other;
 i=0;while(g(line,i)!=0){if(g(line,i)==124)break;i=i+1;}if(g(line,i)==0)return -1;
 j=0;while(j<i){left[j]=g(line,j);j=j+1;}while(j>0){if(left[j-1]!=32)break;j=j-1;}left[j]=0;
 k=i+1;while(g(line,k)==32)k=k+1;j=0;while(g(line,k)!=0){right[j]=g(line,k);j=j+1;k=k+1;}right[j]=0;
 if(left[0]==0){out("pipe: missing command\n");return 2;}if(right[0]==0){out("pipe: missing command\n");return 2;}
 if(blackjack_pipe(fds)<0){out("pipe: create failed\n");return 1;}
 saved=blackjack_dup2(1,7);if(saved<0){blackjack_close(fds[0]);blackjack_close(fds[1]);return 1;}
 blackjack_dup2(fds[1],1);blackjack_close(fds[1]);a=spawn_external(left,path,pwd);
 blackjack_dup2(7,1);blackjack_close(7);
 if(a<0){blackjack_close(fds[0]);return 127;}
 saved=blackjack_dup2(0,7);if(saved<0){blackjack_close(fds[0]);blackjack_wait(a,&other);return 1;}
 blackjack_dup2(fds[0],0);blackjack_close(fds[0]);b=spawn_external(right,path,pwd);
 blackjack_dup2(7,0);blackjack_close(7);
 if(b<0){blackjack_wait(a,&other);return 127;}
 status=1;blackjack_wait(a,&other);if(blackjack_wait(b,&status)<0)return 1;return status;}
int builtin(int line,int handled,int path,int pwd){char full[128];put(handled,0,1);if(seq(line,"help")){out("help version pwd cd set show exit\noperators  ;  &&  ||  |\nPATH      /bin:/usr/bin:/usr/local/bin:/sbin:/usr/sbin\n");return 0;}if(seq(line,"version")){out("Blackjack/T32 0.0.35\n");return 0;}if(seq(line,"uname")){out("Blackjack/T32 0.0.35\n");return 0;}if(seq(line,"pwd")){out(pwd);out("\n");return 0;}if(seq(line,"cd")){if(blackjack_chdir("/root")<0){out("cd: not found\n");return 1;}copy(pwd,"/root",96);env_pwd(pwd);return 0;}if(prefix(line,"cd ")){normalize(line+3,full,pwd);if(blackjack_chdir(full)<0){out("cd: not found\n");return 1;}copy(pwd,full,96);env_pwd(pwd);return 0;}if(seq(line,"show")){return env_show_all2();}if(prefix(line,"show ")){return env_show_name2(line+5);}if(prefix(line,"set PATH=")){copy(path,line+9,96);if(env_set_one(line+4)<0){out("set: environment full\n");return 1;}return 0;}if(prefix(line,"set ")){if(env_set_one(line+4)<0){out("set: use NAME=value\n");return 1;}return 0;}if(seq(line,"service named start")){return run_named_service();}if(prefix(line,"kill -9 ")){if(blackjack_kill(parse_num(line+8),9)<0){out("kill: no such process\n");return 1;}return 0;}if(seq(line,"exit"))return 256;put(handled,0,0);return 0;}
int expand_status(int in,int outp,int last){int i;int o;int v;i=0;o=0;while(g(in,i)!=0){if(o>=250)break;if(g(in,i)==36){if(g(in,i+1)==63){v=last;if(v>=100){put(outp,o,48+v/100);o=o+1;}if(v>=10){put(outp,o,48+(v/10)%10);o=o+1;}put(outp,o,48+v%10);o=o+1;i=i+2;}else{put(outp,o,g(in,i));o=o+1;i=i+1;}}else{put(outp,o,g(in,i));o=o+1;i=i+1;}}put(outp,o,0);return 0;}
int execute_one(int line,int path,int pwd,int last){char expanded[256];int handled;int s;int n;handled=0;expand_status(line,expanded,last);n=slen(expanded);while(n>0){if(expanded[n-1]!=32)break;expanded[n-1]=0;n=n-1;}if(n>0){if(expanded[n-1]==38){expanded[n-1]=0;n=n-1;while(n>0){if(expanded[n-1]!=32)break;expanded[n-1]=0;n=n-1;}return run_background(expanded,path,pwd);}}n=0;while(expanded[n]!=0){if(expanded[n]==124){if(expanded[n+1]!=124)return run_pipeline(expanded,path,pwd);}n=n+1;}s=builtin(expanded,&handled,path,pwd);if(s==256)return 256;if(handled)return s;return run_external(expanded,path,pwd);}
int execute(int line,int path,int pwd,int lastp){int scan;int start;int end;int op;int next;int run;int s;scan=0;start=0;op=0;while(1){next=-1;if(g(line,scan)==0)next=0;else if(g(line,scan)==59)next=1;else if(g(line,scan)==38){if(g(line,scan+1)==38)next=2;}else if(g(line,scan)==124){if(g(line,scan+1)==124)next=3;}if(next>=0){end=scan;while(start<end){if(g(line,start)!=32)break;start=start+1;}while(end>start){if(g(line,end-1)!=32)break;end=end-1;}run=1;if(op==2){if(g(lastp,0)!=0)run=0;}if(op==3){if(g(lastp,0)==0)run=0;}if(end>start){put(line,end,0);if(run){s=execute_one(line+start,path,pwd,g(lastp,0));if(s==256)return 1;put(lastp,0,s);}}if(next==0)break;if(next==1){scan=scan+1;op=0;}else{scan=scan+2;op=next;}start=scan;}else scan=scan+1;}return 0;}
int main(void){char line[256];char c[2];char path_value[96];char pwd_value[96];int last_status;int n;int len;int pid;copy(path_value,"/bin:/usr/bin:/usr/local/bin:/sbin:/usr/sbin",96);copy(pwd_value,"/root",96);env_init2();load_profile("/root/.profile");pid=blackjack_spawn("/sbin/ifup","/sbin/ifup -a --read-environment");if(pid>=0)blackjack_wait(pid,&last_status);last_status=0;while(1){n=env_find("PS1");if(n!=0)out(n);else out("# ");len=0;while(len<255){n=blackjack_read(0,c,1);if(n<=0){blackjack_yield();continue;}if(c[0]==13){out("\n");break;}else if(c[0]==10){out("\n");break;}if(c[0]==8){if(len>0){len=len-1;erase_one();}}else if(c[0]==127){if(len>0){len=len-1;erase_one();}}else if(c[0]>=32){if(c[0]<=126){line[len]=c[0];len=len+1;blackjack_write(1,c,1);}}}line[len]=0;if(execute(line,path_value,pwd_value,&last_status))return 0;reap_background();}}

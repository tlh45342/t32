extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_read(int fd,char *buf,int len);
extern int blackjack_open(char *path,int flags);
extern int blackjack_close(int fd);
extern int blackjack_getargs(char *buf,int len);
extern int vi_mem_get(int addr);
extern int vi_mem_set(int addr,int value);
extern int vi_mem_getw(int addr);
extern int vi_mem_setw(int addr,int value);

int T(void){return 475392;}
int F(void){return 475136;}
int M(void){return 491776;}
int L(void){return vi_mem_getw(491872);}
int P(void){return vi_mem_getw(491876);}
int TOP(void){return vi_mem_getw(491880);}
int MOD(void){return vi_mem_getw(491884);}
int setL(int v){return vi_mem_setw(491872,v);}
int setP(int v){return vi_mem_setw(491876,v);}
int setTOP(int v){return vi_mem_setw(491880,v);}
int setMOD(int v){return vi_mem_setw(491884,v);}
int tb(int i){return vi_mem_get(T()+i);}
int ts(int i,int v){return vi_mem_set(T()+i,v);}
int slen(int s){int n;n=0;while(vi_mem_get(s+n)!=0)n=n+1;return n;}
int out(int s){int n;n=0;while(vi_mem_get(s+n)!=0)n=n+1;return blackjack_write(1,s,n);}
int outmem(int s){return blackjack_write(1,s,slen(s));}
int setmsg(int s){int i;i=0;while(vi_mem_get(s+i)!=0){if(i>=78)break;vi_mem_set(M()+i,vi_mem_get(s+i));i=i+1;}vi_mem_set(M()+i,0);return 0;}
int key(void){int c;int n;c=0;n=blackjack_read(0,&c,1);if(n==1)return c;return -1;}
int term_clear(void){char q[8];q[0]=27;q[1]=91;q[2]=50;q[3]=74;q[4]=27;q[5]=91;q[6]=72;q[7]=0;blackjack_write(1,q,7);return 0;}
int emit_num(int v){char b[12];int n;int i;if(v==0){b[0]=48;blackjack_write(1,b,1);return 0;}n=0;while(v>0){b[n]=48+(v%10);n=n+1;v=v/10;}i=n;while(i>0){i=i-1;blackjack_write(1,b+i,1);}return 0;}
int term_cursor(int row,int col){int c;c=27;blackjack_write(1,&c,1);c=91;blackjack_write(1,&c,1);emit_num(row+1);c=59;blackjack_write(1,&c,1);emit_num(col+1);c=72;blackjack_write(1,&c,1);return 0;}
int line_of(int p){int i;int n;i=0;n=0;while(i<p){if(i>=L())break;if(tb(i)==10)n=n+1;i=i+1;}return n;}
int line_start(int line){int i;int n;if(line==0)return 0;i=0;n=0;while(i<L()){if(tb(i)==10){n=n+1;if(n==line)return i+1;}i=i+1;}return L();}
int line_end(int p){while(p<L()){if(tb(p)==10)break;p=p+1;}return p;}
int col_of(int p){int s;s=p;while(s>0){if(tb(s-1)==10)break;s=s-1;}return p-s;}
int line_count(void){int i;int n;i=0;n=1;while(i<L()){if(tb(i)==10)n=n+1;i=i+1;}return n;}
int insert_char(int c){int i;if(L()>=16383){setmsg("buffer full");return 0;}i=L();while(i>P()){ts(i,tb(i-1));i=i-1;}ts(P(),c);setP(P()+1);setL(L()+1);setMOD(1);return 0;}
int delete_at(void){int i;if(P()>=L())return 0;if(tb(P())==10)return 0;i=P();while(i+1<L()){ts(i,tb(i+1));i=i+1;}setL(L()-1);setMOD(1);return 0;}
int delete_line(void){int a;int b;int cut;int i;a=line_start(line_of(P()));b=line_end(a);if(b<L())b=b+1;cut=b-a;if(a==0){if(b==L()){setL(0);setP(0);setMOD(1);return 0;}}i=a;while(b<L()){ts(i,tb(b));i=i+1;b=b+1;}setL(L()-cut);setP(a);if(P()>=L()){if(L()>0)setP(L()-1);else setP(0);}if(P()<L()){if(tb(P())==10){if(P()>0)setP(P()-1);}}setMOD(1);return 0;}
int move_vert(int d){int l;int c;int n;int s;int e;l=line_of(P());c=col_of(P());n=line_count();if(d<0){if(l==0)return 0;l=l-1;}else{if(l+1>=n)return 0;l=l+1;}s=line_start(l);e=line_end(s);setP(s+c);if(P()>e)setP(e);if(P()==e){if(e>s)setP(e-1);}return 0;}
int load_file(void){int fd;int n;setL(0);fd=blackjack_open(F(),0);if(fd<0){setmsg("[New File]");return 0;}while(L()<16383){n=blackjack_read(fd,T()+L(),16383-L());if(n<=0)break;setL(L()+n);}blackjack_close(fd);if(L()>=16383)setmsg("file truncated to editor capacity");return 0;}
int save_file(void){int fd;int n;int off;fd=blackjack_open(F(),577);if(fd<0){setmsg("write failed");return -1;}off=0;while(off<L()){n=blackjack_write(fd,T()+off,L()-off);if(n<=0){blackjack_close(fd);setmsg("write failed");return -1;}off=off+n;}blackjack_close(fd);setMOD(0);setmsg("written");return 0;}
int put_visible(int a,int b){int n;n=b-a;if(n>79)n=79;if(n>0)blackjack_write(1,T()+a,n);return 0;}
int redraw(int insert){int cur;int row;int l;int s;int e;int n;cur=line_of(P());if(cur<TOP())setTOP(cur);if(cur>=TOP()+23)setTOP(cur-22);term_clear();row=0;l=TOP();n=line_count();while(row<23){if(l>=n)out("~");else{s=line_start(l);e=line_end(s);put_visible(s,e);}out("\n");row=row+1;l=l+1;}if(insert!=0)out("I  ");else out("N  ");if(MOD()!=0)out("* ");else out("  ");outmem(F());if(vi_mem_get(M())!=0){out("  ");outmem(M());}row=cur-TOP();n=col_of(P());if(n>79)n=79;term_cursor(row,n);return 0;}
int erase_echo(void){char q[3];q[0]=8;q[1]=32;q[2]=8;blackjack_write(1,q,3);return 0;}
int command(void){char cmd[64];int c;int n;int k;n=0;term_cursor(24,0);out(":");while(1){k=key();if(k<0)continue;c=k;if(c==13)break;if(c==10)break;if(c==27)return 0;if(c==8){if(n>0){n=n-1;erase_echo();}}else if(c==127){if(n>0){n=n-1;erase_echo();}}else if(c>=32){if(c<127){if(n<63){cmd[n]=c;n=n+1;blackjack_write(1,&c,1);}}}}cmd[n]=0;if(n==1){if(cmd[0]==119){save_file();return 0;}if(cmd[0]==113){if(MOD()!=0){setmsg("No write since last change (use :q!)");return 0;}return 1;}}if(n==2){if(cmd[0]==113){if(cmd[1]==33)return 1;}if(cmd[0]==119){if(cmd[1]==113){if(save_file()==0)return 1;return 0;}}}setmsg("? unknown command");return 0;}
int get_filename(void){char line[256];int i;int j;blackjack_getargs(line,256);i=0;while(line[i]!=0){if(line[i]==32)break;i=i+1;}while(line[i]==32)i=i+1;j=0;while(line[i]!=0){if(j>=191)break;vi_mem_set(F()+j,line[i]);j=j+1;i=i+1;}vi_mem_set(F()+j,0);return j;}
int main(void){int insert;int pending_g;int pending_d;int k;int e;int s;if(get_filename()==0){out("usage: vi FILE\n");return 2;}vi_mem_set(M(),0);setP(0);setTOP(0);setMOD(0);load_file();insert=0;pending_g=0;pending_d=0;while(1){redraw(insert);k=key();vi_mem_set(M(),0);if(k<0)continue;if(insert!=0){if(k==27){insert=0;continue;}if(k==8){if(P()>0){if(tb(P()-1)!=10){setP(P()-1);delete_at();}}continue;}if(k==127){if(P()>0){if(tb(P()-1)!=10){setP(P()-1);delete_at();}}continue;}if(k==13)k=10;if(k>=32){if(k<127)insert_char(k);}else if(k==10)insert_char(k);else if(k==9)insert_char(k);continue;}if(pending_g!=0){pending_g=0;if(k==103){setP(0);setTOP(0);}continue;}if(pending_d!=0){pending_d=0;if(k==100)delete_line();continue;}if(k==105){insert=1;continue;}if(k==97){if(P()<L()){if(tb(P())!=10)setP(P()+1);}insert=1;continue;}if(k==104){s=line_start(line_of(P()));if(P()>s)setP(P()-1);continue;}if(k==108){e=line_end(P());if(P()<e){if(P()<L())setP(P()+1);}continue;}if(k==106){move_vert(1);continue;}if(k==107){move_vert(-1);continue;}if(k==48){setP(line_start(line_of(P())));continue;}if(k==36){s=line_start(line_of(P()));e=line_end(P());if(e>s)setP(e-1);else setP(e);continue;}if(k==120){delete_at();continue;}if(k==111){e=line_end(P());setP(e);if(P()<L())setP(P()+1);insert_char(10);insert=1;continue;}if(k==71){e=line_count();if(e>0)setP(line_start(e-1));if(e>23)setTOP(e-23);else setTOP(0);continue;}if(k==103){pending_g=1;continue;}if(k==100){pending_d=1;continue;}if(k==58){if(command()!=0){term_clear();return 0;}continue;}}}

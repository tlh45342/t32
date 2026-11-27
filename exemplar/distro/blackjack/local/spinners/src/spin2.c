/* Portable spinner: cursor-neutral framebuffer cell via BLACKJACK syscall 37.
 * --test runs a finite 32-frame diagnostic and writes counters to stdout.
 */
extern int blackjack_console_cell(int args);
extern int blackjack_yield(void);
extern int blackjack_getargs(int buf,int length);
extern int blackjack_peek(int address);
extern int blackjack_write(int fd,int buf,int length);
int emit(int s){int n;n=0;while(blackjack_peek(s+n)!=0)n=n+1;return blackjack_write(1,s,n);}
int number(int v){char b[16];int n;int i;int t;n=0;while((v>0)+(n==0)){b[n]=48+v%10;v=v/10;n=n+1;}i=0;while(i<n/2){t=b[i];b[i]=b[n-1-i];b[n-1-i]=t;i=i+1;}return blackjack_write(1,b,n);}
int test_requested(int args){int i;i=0;while(blackjack_peek(args+i)!=0){if(blackjack_peek(args+i)==45){if(blackjack_peek(args+i+1)==45){if(blackjack_peek(args+i+2)==116){if(blackjack_peek(args+i+3)==101){if(blackjack_peek(args+i+4)==115){if(blackjack_peek(args+i+5)==116)return 1;}}}}}i=i+1;}return 0;}
int main(void){
 int cell[4];char args[96];int test;int count;int phase;int i;int rc;
 blackjack_getargs(args,96);test=test_requested(args);
 cell[0]=3;cell[1]=48;cell[3]=11;
 count=0;phase=0;
 if(test)emit("spin2: test mode, 32 frames\n");
 while(1){
  i=0;while(i<256){blackjack_yield();i=i+1;}
  if(phase==0)cell[2]=124;
  if(phase==1)cell[2]=47;
  if(phase==2)cell[2]=45;
  if(phase==3)cell[2]=92;
  rc=blackjack_console_cell(cell);
  if(rc<0){emit("spin2: console_cell failed\n");return 1;}
  count=count+1;phase=phase+1;if(phase==4)phase=0;
  if(test){if(count==8){emit("spin2: frames=");number(count);emit("\n");}
   if(count==16){emit("spin2: frames=");number(count);emit("\n");}
   if(count==24){emit("spin2: frames=");number(count);emit("\n");}
   if(count==32){emit("spin2: PASS frames=");number(count);emit("\n");return 0;}}
 }
 return 0;
}

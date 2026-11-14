extern int blackjack_pipe(int *fds);
extern int blackjack_read(int fd,char *buf,int count);
extern int blackjack_write(int fd,char *buf,int count);
extern int blackjack_close(int fd);
extern int blackjack_spawn(char *path);
extern int blackjack_wait(int pid,int *status);
int main(void)
{
 int f[2];int pid;int status;char data[4];int iteration;
 iteration=0;
 while(iteration<12){
  if(blackjack_pipe(f)!=0)return 11;
  pid=blackjack_spawn("/usr/local/bin/pipechild");if(pid<2)return 12;
  if(blackjack_close(f[1])!=0)return 13;
  if(blackjack_wait(pid,&status)!=pid)return 14;
  if(status!=0)return 15;
  if(blackjack_read(f[0],data,4)!=4)return 16;
  if(data[0]!=67)return 17;
  if(data[1]!=72)return 18;
  if(data[2]!=73)return 19;
  if(data[3]!=76)return 20;
  if(blackjack_read(f[0],data,1)!=0)return 21;
  if(blackjack_close(f[0])!=0)return 22;
  iteration=iteration+1;
 }
 blackjack_write(1,"PIPE INHERIT PASS\n",18);
 return 0;
}

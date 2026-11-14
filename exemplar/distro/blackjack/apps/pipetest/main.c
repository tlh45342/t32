extern int blackjack_pipe(int *fds);
extern int blackjack_read(int fd,char *buf,int count);
extern int blackjack_write(int fd,char *buf,int count);
extern int blackjack_close(int fd);
int main(void){int f[2];char in[8];char msg[8];int n;msg[0]=80;msg[1]=73;msg[2]=80;msg[3]=69;if(blackjack_pipe(f)!=0)return 11;if(f[0]<3)return 12;if(f[1]<3)return 13;if(blackjack_read(f[0],in,4)!=-11)return 14;if(blackjack_write(f[1],msg,4)!=4)return 15;n=blackjack_read(f[0],in,4);if(n!=4)return 16;if(in[0]!=80)return 17;if(in[1]!=73)return 18;if(in[2]!=80)return 19;if(in[3]!=69)return 20;if(blackjack_close(f[1])!=0)return 21;if(blackjack_read(f[0],in,1)!=0)return 22;if(blackjack_close(f[0])!=0)return 23;blackjack_write(1,"PIPE SPRINT1 PASS\n",18);return 0;}

extern int blackjack_write(int fd,char *p,int n);
int main(void){char s[5];s[0]=27; s[1]=91; s[2]=48; s[3]=109;if(blackjack_write(1,s,4)==4)return 0;return 1;}

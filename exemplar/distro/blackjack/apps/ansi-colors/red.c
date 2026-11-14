extern int blackjack_write(int fd,char *p,int n);
int main(void){char s[6];s[0]=27; s[1]=91; s[2]=51; s[3]=49; s[4]=109;if(blackjack_write(1,s,5)==5)return 0;return 1;}

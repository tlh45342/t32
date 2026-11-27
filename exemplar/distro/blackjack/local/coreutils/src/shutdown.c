extern int blackjack_write(int fd,int b,int n); extern int blackjack_poweroff(void);
int main(void){blackjack_write(1,"System halted.\n",15);blackjack_poweroff();return 0;}

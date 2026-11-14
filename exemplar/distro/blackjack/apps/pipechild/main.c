extern int blackjack_write(int fd,char *buf,int count);extern int blackjack_close(int fd);int main(void){if(blackjack_write(4,"CHIL",4)!=4)return 11;if(blackjack_close(4)!=0)return 12;return 0;}

extern int blackjack_write(int fd, char *buffer, int length);
int main(void)
{
    char seq[8];
    seq[0]=27; seq[1]=91; seq[2]=50; seq[3]=74;
    seq[4]=27; seq[5]=91; seq[6]=72; seq[7]=0;
    if(blackjack_write(1,seq,7)!=7)return 1;
    return 0;
}

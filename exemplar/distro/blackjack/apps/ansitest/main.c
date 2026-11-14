extern int blackjack_write(int fd, char *buffer, int length);
int main(void)
{
    char s[20];
    s[0]=27;s[1]=91;s[2]=50;s[3]=74;
    s[4]=27;s[5]=91;s[6]=72;
    if (blackjack_write(1,s,7)!=7) return 1;
    s[0]=27;s[1]=91;s[2]=51;s[3]=59;s[4]=53;s[5]=102;
    if (blackjack_write(1,s,6)!=6) return 2;
    s[0]=27;s[1]=91;s[2]=50;s[3]=75;
    if (blackjack_write(1,s,4)!=4) return 3;
    s[0]=65;s[1]=78;s[2]=83;s[3]=73;s[4]=32;
    s[5]=83;s[6]=80;s[7]=82;s[8]=73;s[9]=78;s[10]=84;
    s[11]=51;s[12]=32;s[13]=80;s[14]=65;s[15]=83;s[16]=83;s[17]=10;
    if (blackjack_write(1,s,18)!=18) return 4;
    s[0]=27;s[1]=91;s[2]=51;s[3]=50;s[4]=109;
    if (blackjack_write(1,s,5)!=5) return 5;
    s[0]=71;s[1]=82;s[2]=69;s[3]=69;s[4]=78;s[5]=10;
    if (blackjack_write(1,s,6)!=6) return 6;
    s[0]=27;s[1]=91;s[2]=48;s[3]=109;
    if (blackjack_write(1,s,4)!=4) return 7;
    return 0;
}

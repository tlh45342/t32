/* Blackjack/T32 NIC inventory; only the known T3N1 slot is probed. */
extern int blackjack_write(int fd,char *buffer,int count);
extern int net_mmio_read32(int address);
int main(void) {
    int id;
    int status;
    int lo;
    int hi;
    int i;
    int v;
    int digit;
    char mac[18];
    int bytes[6];
    id=net_mmio_read32(0x90005000);
    blackjack_write(1,"Blackjack/T32 network hardware\n",31);
    blackjack_write(1,"lo: software loopback 127.0.0.1/8 (UP)\n",39);
    if(id!=0x54334e31) {
        blackjack_write(1,"No supported NIC detected\n",26);
        return 0;
    }
    blackjack_write(1,"eth0: T3N1 MMIO=0x90005000\n",27);
    status=net_mmio_read32(0x90005004);
    if(status%2)blackjack_write(1,"  link: up\n",11);
    else blackjack_write(1,"  link: down\n",13);
    lo=net_mmio_read32(0x90005014);
    hi=net_mmio_read32(0x90005018);
    bytes[0]=lo%256;
    bytes[1]=(lo/256)%256;
    bytes[2]=(lo/65536)%256;
    bytes[3]=(lo/16777216)%256;
    bytes[4]=hi%256;
    bytes[5]=(hi/256)%256;
    i=0;
    while(i<6) {
        v=bytes[i];
        digit=v/16;
        if(digit<10)mac[i*3]=48+digit;
        else mac[i*3]=55+digit;
        digit=v%16;
        if(digit<10)mac[i*3+1]=48+digit;
        else mac[i*3+1]=55+digit;
        mac[i*3+2]=58;
        i=i+1;
    }
    mac[17]=10;
    blackjack_write(1,"  MAC: ",7);
    blackjack_write(1,mac,18);
    return 0;
}

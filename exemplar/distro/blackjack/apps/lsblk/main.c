/* Native T3D1 lsblk port. Original O:/local/util-linux/lsblk.c
 * expects Linux sysfs; T32 uses T3D1 MMIO for capacity discovery.
 */
extern int blackjack_write(int fd, char *p, int n);
extern int blackjack_disk_sectors(int device);
int number(int v) {
    char tmp[16];
    char out[16];
    int n;
    int i;
    n=0;
    if(v==0){tmp[n]=48;n=n+1;}
    while(v>0){tmp[n]=48+v%10;n=n+1;v=v/10;}
    i=0;while(n>0){n=n-1;out[i]=tmp[n];i=i+1;}
    return blackjack_write(1,out,i);
}
int main(void) {
    int i;
    int sectors;
    blackjack_write(1,"NAME       SIZE TYPE MOUNTPOINT\n",32);
    i=0;
    while(i<4) {
        sectors=blackjack_disk_sectors(i);
        if(sectors>0) {
            blackjack_write(1,"td",2);
            if(i==0)blackjack_write(1,"a",1);
            if(i==1)blackjack_write(1,"b",1);
            if(i==2)blackjack_write(1,"c",1);
            if(i==3)blackjack_write(1,"d",1);
            blackjack_write(1,"       ",7);
            number(sectors/2048);
            blackjack_write(1,"M disk\n",7);
            if(i==0)blackjack_write(1,"tda1          - part /\n",23);
        }
        i=i+1;
    }
    return 0;
}

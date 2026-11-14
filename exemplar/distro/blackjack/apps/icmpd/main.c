/* Minimal Blackjack/T32 ARP + ICMP echo responder.  Deliberately not a full IP stack. */
extern int puts(char *s); extern int putchar(int c); extern int blackjack_yield(void);
extern int blackjack_write(int fd,int b,int n);
extern int net_mmio_read32(int a); extern int net_mmio_write32(int a,int v);
extern int net_mmio_read8(int a); extern int net_mmio_write8(int a,int v); extern int blackjack_ioctl(int fd,int req,char*arg);
int rb(int o){return net_mmio_read8(0x90005700+o);}
int wb(int o,int v){return net_mmio_write8(0x90005100+o,v);}
int bit(int v,int b){return (v/b)-(v/(b*2))*2;}
int hd(int v){v=v-(v/16)*16;if(v<10)return 48+v;return 65+v-10;}
int ph(int v){putchar(hd(v/16));putchar(hd(v));return 0;}
int pip(int n){puts("10.0.0."); if(n>=100)putchar(48+n/100);if(n>=10)putchar(48+(n/10)-(n/100)*10);putchar(48+n-(n/10)*10);putchar(10);return 0;}
int local_octet(void){char b[32];if(blackjack_ioctl(0,0x8915,b)<0)return 0;return b[16];}
int macb(int i){int l;int h;l=net_mmio_read32(0x90005014);h=net_mmio_read32(0x90005018);if(i==0)return l-(l/256)*256;if(i==1)return (l/256)-(l/65536)*256;if(i==2)return (l/65536)-(l/16777216)*256;if(i==3)return l/16777216;if(i==4)return h-(h/256)*256;return (h/256)-(h/65536)*256;}
int txsend(int n){net_mmio_write32(0x9000500C,n);net_mmio_write32(0x90005008,1);return 0;}
int ack(void){net_mmio_write32(0x90005008,2);return 0;}
int copy_src_to_dst(void){int i;i=0;while(i<6){wb(i,rb(6+i));i=i+1;}i=0;while(i<6){wb(6+i,macb(i));i=i+1;}return 0;}
int arp_reply(int me){char a[12];int i;a[0]=rb(31);a[1]=0;a[2]=0;a[3]=10;i=0;while(i<6){a[4+i]=rb(22+i);i=i+1;}blackjack_ioctl(0,0x89f2,a);copy_src_to_dst();wb(12,8);wb(13,6);wb(14,0);wb(15,1);wb(16,8);wb(17,0);wb(18,6);wb(19,4);wb(20,0);wb(21,2);i=0;while(i<6){wb(22+i,macb(i));i=i+1;}wb(28,10);wb(29,0);wb(30,0);wb(31,me);i=0;while(i<6){wb(32+i,rb(22+i));i=i+1;}i=0;while(i<4){wb(38+i,rb(28+i));i=i+1;}i=42;while(i<60){wb(i,0);i=i+1;}txsend(60);return 0;}
int sum16(int start,int n){int s;int i;int w;s=0;i=0;while(i<n){w=rb(start+i)*256;if(i+1<n)w=w+rb(start+i+1);s=s+w;while(s>=65536)s=(s-65536)+1;i=i+2;}return s;}
int icmp_reply(int me,int n){int i;int iplen;int iclen;int s;int c;copy_src_to_dst();wb(12,8);wb(13,0);iplen=rb(16)*256+rb(17);iclen=iplen-20;i=14;while(i<34){wb(i,rb(i));i=i+1;}wb(22,64);wb(24,0);wb(25,0);i=0;while(i<4){wb(26+i,rb(30+i));i=i+1;}wb(30,10);wb(31,0);wb(32,0);wb(33,me);wb(34,0);wb(35,0);i=4;while(i<iclen){wb(34+i,rb(34+i));i=i+1;}s=0;i=0;while(i<iclen){c=net_mmio_read8(0x90005100+34+i)*256;if(i+1<iclen)c=c+net_mmio_read8(0x90005100+35+i);s=s+c;while(s>=65536)s=(s-65536)+1;i=i+2;}c=65535-s;wb(36,c/256);wb(37,c-(c/256)*256);s=0;i=14;while(i<34){c=net_mmio_read8(0x90005100+i)*256+net_mmio_read8(0x90005100+i+1);s=s+c;while(s>=65536)s=(s-65536)+1;i=i+2;}c=65535-s;wb(24,c/256);wb(25,c-(c/256)*256);i=14+iplen;while(i<60){wb(i,0);i=i+1;}if(14+iplen<60)txsend(60);else txsend(14+iplen);return 0;}
int is_arpreq(int n,int me){if(n<42)return 0;if(rb(12)!=8)return 0;if(rb(13)!=6)return 0;if(rb(20)!=0)return 0;if(rb(21)!=1)return 0;if(rb(38)!=10)return 0;if(rb(39)!=0)return 0;if(rb(40)!=0)return 0;if(rb(41)!=me)return 0;return 1;}
int is_echo(int n,int me){if(n<42)return 0;if(rb(12)!=8)return 0;if(rb(13)!=0)return 0;if(rb(23)!=1)return 0;if(rb(30)!=10)return 0;if(rb(31)!=0)return 0;if(rb(32)!=0)return 0;if(rb(33)!=me)return 0;if(rb(34)!=8)return 0;return 1;}
int main(void){int me;int st;int n;me=local_octet();puts("icmpd: T32 ARP/ICMP shim");blackjack_write(1,"icmpd: address 10.0.0.",25);if(me>=10)putchar(48+me/10);putchar(48+me-(me/10)*10);putchar(10);while(1){st=net_mmio_read32(0x90005004);if(bit(st,1)==0){puts("icmpd: link down");return 1;}if(bit(st,4)){n=net_mmio_read32(0x90005010);if(is_arpreq(n,me)){arp_reply(me);}else if(is_echo(n,me)){icmp_reply(me,n);}ack();}blackjack_yield();}return 0;}

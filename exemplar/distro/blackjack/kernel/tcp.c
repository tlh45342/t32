/* BLACKJACK/T32 TCP sprint 1: IPv4 protocol 6, checksum and SYN TX.
 * No connection establishment or application TCP API in this sprint.
 * Wire fields are network byte order. All bounds checked before reading.
 */
extern int net_rx8(int offset);
extern int net_tx8(int offset,int value);
extern int net_send(int length);
extern int net_checksum_tx(int offset,int length);
extern int net_write_ip_tx(int offset,int ip);
extern int net_write_local_mac_tx(int offset);
extern int net_arp_find(int ip,int out);
extern int net_arp_request(int ip);
extern int net_same_subnet(int a,int b,int mask);
extern int mem_u32(int address);
extern int mem_u8(int address);
extern int t32_net_read32(int address);
extern int blackjack_net_poll(void);
extern int net_ip_from_rx(int offset);

int tcp_rx16(int p){return net_rx8(p)*256+net_rx8(p+1);}
int tcp_rx32(int p){return tcp_rx16(p)*65536+tcp_rx16(p+2);}
int tcp_tx16(int p,int v){net_tx8(p,(v/256)%256);net_tx8(p+1,v%256);return 0;}
int tcp_tx32(int p,int v){tcp_tx16(p,v/65536);tcp_tx16(p+2,v%65536);return 0;}

/* Internet checksum: fold carries on every word to avoid signed overflow.
 * Input sum is the pseudoheader sum, or zero for a standalone header.
 */
int tcp_fold(int sum,int word){sum=sum+word;while(sum>=65536)sum=sum-65535;return sum;}
int tcp_checksum_rx(int start,int length){
 int sum;int i;int w;int src;int dst;
 src=net_ip_from_rx(26);dst=net_ip_from_rx(30);sum=0;
 sum=tcp_fold(sum,(src/65536)%65536);sum=tcp_fold(sum,src%65536);
 sum=tcp_fold(sum,(dst/65536)%65536);sum=tcp_fold(sum,dst%65536);
 sum=tcp_fold(sum,6);sum=tcp_fold(sum,length);
 i=0;while(i<length){
  w=net_rx8(start+i)*256;
  if(i+1<length)w=w+net_rx8(start+i+1);
  sum=tcp_fold(sum,w);i=i+2;
 }
 return 65535-sum;
}
/* TX checksum is computed from explicitly constructed 20-byte SYN header. */
int tcp_syn_checksum(int dst,int sport,int dport,int seq){
 int sum;int src;
 src=mem_u32(0x00005b00);sum=0;
 sum=tcp_fold(sum,(src/65536)%65536);sum=tcp_fold(sum,src%65536);
 sum=tcp_fold(sum,(dst/65536)%65536);sum=tcp_fold(sum,dst%65536);
 sum=tcp_fold(sum,6);sum=tcp_fold(sum,20);
 sum=tcp_fold(sum,sport);sum=tcp_fold(sum,dport);
 sum=tcp_fold(sum,(seq/65536)%65536);sum=tcp_fold(sum,seq%65536);
 sum=tcp_fold(sum,0);sum=tcp_fold(sum,0);
 sum=tcp_fold(sum,0x5002);sum=tcp_fold(sum,512);
 sum=tcp_fold(sum,0);sum=tcp_fold(sum,0);
 return 65535-sum;
}
/* Return 1 for validated SYN, 0 for other valid segments, negative for invalid. */
int tcp_receive_ipv4(int frame_len){
 int ihl;int total;int off;int len;int src;int dst;int flags;
 if(frame_len<54)return -22;
 if(net_rx8(12)!=8)return -22;if(net_rx8(13)!=0)return -22;
 if(net_rx8(14)/16!=4)return -22;
 ihl=(net_rx8(14)%16)*4;if(ihl<20)return -22;
 total=tcp_rx16(16);if(total<ihl+20)return -22;
 if(total+14>frame_len)return -22;
 if(net_rx8(23)!=6)return -22;
 off=14+ihl;len=total-ihl;
 if((net_rx8(off+12)/16)*4<20)return -22;
 if((net_rx8(off+12)/16)*4>len)return -22;
 src=net_ip_from_rx(26);dst=net_ip_from_rx(30);
 if(tcp_checksum_rx(off,len)!=0)return -74;
 flags=net_rx8(off+13);
 if(flags%4>=2)return 1;
 return 0;
}
/* Send one SYN via the existing ARP and IPv4 path. No retries yet. */
int tcp_send_syn(int dst,int dport,int sport,int seq){
 int src;int mask;int next;int gw;int mac;int i;int c;
 if(dport<1)return -22;if(dport>65535)return -22;
 if(sport<1)return -22;if(sport>65535)return -22;
 src=mem_u32(0x00005b00);if(src==0)return -101;
 mask=mem_u32(0x00005b04);next=dst;
 if(net_same_subnet(dst,src,mask)==0){
  gw=mem_u32(0x00005b08);if(gw==0)return -101;next=gw;
 }
 mac=0x00005bd0;
 if(net_arp_find(next,mac)==0){net_arp_request(next);return -11;}
 i=0;while(i<6){net_tx8(i,mem_u8(mac+i));i=i+1;}
 net_write_local_mac_tx(6);net_tx8(12,8);net_tx8(13,0);
 net_tx8(14,69);net_tx8(15,0);tcp_tx16(16,40);
 tcp_tx16(18,0);tcp_tx16(20,0);net_tx8(22,64);net_tx8(23,6);
 tcp_tx16(24,0);net_write_ip_tx(26,src);net_write_ip_tx(30,dst);
 c=net_checksum_tx(14,20);tcp_tx16(24,c);
 tcp_tx16(34,sport);tcp_tx16(36,dport);tcp_tx32(38,seq);
 tcp_tx32(42,0);net_tx8(46,0x50);net_tx8(47,2);
 tcp_tx16(48,512);tcp_tx16(50,0);tcp_tx16(52,0);
 c=tcp_syn_checksum(dst,sport,dport,seq);tcp_tx16(50,c);
 i=54;while(i<60){net_tx8(i,0);i=i+1;}
 return net_send(60);
}

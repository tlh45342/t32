/* BLACKJACK/T32 minimal IPv4 UDP transport.
 * One bounded datagram mailbox per process.  Syscalls 33-35 are deliberately
 * transport-specific for now; later socket descriptors can wrap this layer.
 * Guest packet layout: destination IPv4, destination port, source IPv4,
 * source port, length, followed by up to 512 payload bytes (32-bit fields).
 */
extern int process_current_slot(void);
extern int mem_u32(int a);
extern int mem_u8(int a);
extern int t32_ram_word_write_raw(int a,int v);
extern int t32_ram_byte_write_raw(int a,int v);
extern int t32_net_read32(int a);
extern int net_rx8(int a);
extern int net_tx8(int a,int v);
extern int net_send(int n);
extern int net_checksum_tx(int o,int n);
extern int net_write_local_mac_tx(int o);
extern int net_write_ip_tx(int o,int ip);
extern int net_ip_from_rx(int o);
extern int net_arp_find(int ip,int out);
extern int net_arp_request(int ip);
extern int net_same_subnet(int a,int b,int mask);
extern int blackjack_net_poll(void);

int udp_slot_base(int slot){return 0x00030000+slot*576;}
int udp_reset_slot(int slot){int b;b=udp_slot_base(slot);t32_ram_word_write_raw(b,0);t32_ram_word_write_raw(b+4,0);return 0;}
int udp_port(int slot){return mem_u32(udp_slot_base(slot));}
int udp_pending(int slot){return mem_u32(udp_slot_base(slot)+4);}
int udp_store(int slot,int src,int sport,int dport){int b;int i;int len;int payload;int from_rx;
 len=mem_u32(0x00032000);payload=mem_u32(0x00032004);from_rx=mem_u32(0x00032008);
 if(slot<1)return -1;if(slot>=8)return -1;
 if(udp_pending(slot)!=0)return -11;
 if(len<0)return -22;if(len>512)return -90;
 b=udp_slot_base(slot);t32_ram_word_write_raw(b+8,src);
 t32_ram_word_write_raw(b+12,sport);t32_ram_word_write_raw(b+16,mem_u32(0x0003200c));
 t32_ram_word_write_raw(b+20,dport);t32_ram_word_write_raw(b+24,len);
 i=0;while(i<len){if(from_rx!=0)t32_ram_byte_write_raw(b+28+i,net_rx8(payload+i));
 else t32_ram_byte_write_raw(b+28+i,mem_u8(payload+i));i=i+1;}
 t32_ram_word_write_raw(b+4,1);return len;
}
int blackjack_sys_udp_bind(int port){int slot;int i;
 if(port<1)return -22;if(port>65535)return -22;
 slot=process_current_slot();i=1;
 while(i<8){if(i!=slot){if(udp_port(i)==port)return -98;}i=i+1;}
 t32_ram_word_write_raw(udp_slot_base(slot),port);
 t32_ram_word_write_raw(udp_slot_base(slot)+4,0);return 0;
}
int blackjack_sys_udp_recv(int packet){int slot;int b;int n;int i;
 slot=process_current_slot();b=udp_slot_base(slot);
 if(udp_pending(slot)==0)blackjack_net_poll();
 if(udp_pending(slot)==0)return -11;
 n=mem_u32(b+24);if(n<0)return -22;if(n>512)return -90;
 t32_ram_word_write_raw(packet,mem_u32(b+16));
 t32_ram_word_write_raw(packet+4,mem_u32(b+20));
 t32_ram_word_write_raw(packet+8,mem_u32(b+8));
 t32_ram_word_write_raw(packet+12,mem_u32(b+12));
 t32_ram_word_write_raw(packet+16,n);
 i=0;while(i<n){t32_ram_byte_write_raw(packet+20+i,mem_u8(b+28+i));i=i+1;}
 t32_ram_word_write_raw(b+4,0);return n;
}
int udp_deliver(int dst,int dport,int src,int sport){int i;int rc;
 t32_ram_word_write_raw(0x0003200c,dst);
 i=1;while(i<8){if(udp_port(i)==dport){rc=udp_store(i,src,sport,dport);if(rc>=0)netstat_increment(7);else netstat_increment(8);return rc;}i=i+1;}
 netstat_increment(8);return -111;
}
/* Called by IPv4 input before acknowledging the MMIO receive frame. */
int udp_receive_ethernet(int frame_len){int iplen;int hlen;int u;int length;int dst;int src;int dport;int sport;
 if(frame_len<42)return 0;
 if(net_rx8(23)!=17)return 0;
 hlen=(net_rx8(14)-64)*4;if(hlen<20)return 0;if(hlen>60)return 0;
 u=14+hlen;if(frame_len<u+8)return 0;
 iplen=net_rx8(16)*256+net_rx8(17);
 length=net_rx8(u+4)*256+net_rx8(u+5);
 if(length<8)return 0;if(length>520)return 0;
 if(iplen<hlen+length)return 0;if(frame_len<u+length)return 0;
 src=net_ip_from_rx(26);dst=net_ip_from_rx(30);
 sport=net_rx8(u)*256+net_rx8(u+1);
 dport=net_rx8(u+2)*256+net_rx8(u+3);
 t32_ram_word_write_raw(0x00032000,length-8);
 t32_ram_word_write_raw(0x00032004,u+8);
 t32_ram_word_write_raw(0x00032008,1);
 netstat_increment(5);
 return udp_deliver(dst,dport,src,sport);
}
int blackjack_sys_udp_send(int packet){int slot;int dport;int dst;int src;int sport;int len;int i;int c;int next;int mac;int me;int mask;int gw;int now;int until;
 slot=process_current_slot();sport=udp_port(slot);if(sport==0)return -22;netstat_increment(6);
 dst=mem_u32(packet);dport=mem_u32(packet+4);len=mem_u32(packet+16);
 if(dport<1)return -22;if(dport>65535)return -22;
 if(len<0)return -22;if(len>512)return -90;
 me=mem_u32(0x00005b00);
 if((dst==me)+(dst==2130706433)){
 t32_ram_word_write_raw(0x00032000,len);
 t32_ram_word_write_raw(0x00032004,packet+20);
 t32_ram_word_write_raw(0x00032008,0);
 return udp_deliver(dst,dport,me,sport);}
 if(me==0)return -101;
 mask=mem_u32(0x00005b04);next=dst;
 if(net_same_subnet(dst,me,mask)==0){gw=mem_u32(0x00005b08);if(gw==0)return -101;next=gw;}
 mac=0x00005bd0;
 if(net_arp_find(next,mac)==0){netstat_increment(11);net_arp_request(next);
 now=t32_net_read32(0x90003008);until=now+3;
 while(t32_net_read32(0x90003008)<until){blackjack_net_poll();if(net_arp_find(next,mac)!=0)break;}
 if(net_arp_find(next,mac)==0)return -113;}
 i=0;while(i<6){net_tx8(i,mem_u8(mac+i));i=i+1;}
 net_write_local_mac_tx(6);net_tx8(12,8);net_tx8(13,0);
 net_tx8(14,69);net_tx8(15,0);
 c=28+len;net_tx8(16,c/256);net_tx8(17,c%256);
 net_tx8(18,0);net_tx8(19,0);net_tx8(20,0);net_tx8(21,0);
 net_tx8(22,64);net_tx8(23,17);net_tx8(24,0);net_tx8(25,0);
 net_write_ip_tx(26,me);net_write_ip_tx(30,dst);
 c=net_checksum_tx(14,20);net_tx8(24,c/256);net_tx8(25,c%256);
 net_tx8(34,sport/256);net_tx8(35,sport%256);
 net_tx8(36,dport/256);net_tx8(37,dport%256);
 c=8+len;net_tx8(38,c/256);net_tx8(39,c%256);
 net_tx8(40,0);net_tx8(41,0);
 i=0;while(i<len){net_tx8(42+i,mem_u8(packet+20+i));i=i+1;}
 c=42+len;if(c<60)c=60;return net_send(c);
}


/* Persistent kernel interface counters, isolated from the ARP/UDP mailboxes.
 * 0 RX frames, 1 TX frames, 2 RX drops, 3 ARP RX, 4 ARP TX,
 * 5 UDP RX, 6 UDP TX, 7 UDP delivered, 8 UDP dropped,
 * 9 ICMP RX, 10 ICMP TX, 11 ARP misses.
 */
int netstat_increment(int index){int a;int v;
 if(index<0)return -22;if(index>=12)return -22;
 a=0x00033000+index*4;v=mem_u32(a);
 t32_ram_word_write_raw(a,v+1);return 0;
}
int blackjack_sys_netstat(int out){int i;int a;i=0;
 while(i<12){a=0x00033000+i*4;t32_ram_word_write_raw(out+i*4,mem_u32(a));i=i+1;}
 return 0;
}

from pathlib import Path
r=Path(__file__).resolve().parents[1]
def change(path,old,new):
 p=r/path;s=p.read_text()
 if s.count(old)!=1: raise RuntimeError(f'{path}: expected one match for {old[:55]!r}, found {s.count(old)}')
 p.write_text(s.replace(old,new))
p=r/'kernel/udp.c'
s=p.read_text()
if 'int netstat_increment(' not in s:
 s+='''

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
'''
 p.write_text(s)
change('src/main.c','int net_send(int n){t32_net_write32','extern int netstat_increment(int index);\nint net_send(int n){netstat_increment(1);t32_net_write32')
change('src/main.c','int net_arp_request(int target){int i;int me;me=', 'int net_arp_request(int target){int i;int me;netstat_increment(4);me=')
change('src/main.c','int net_arp_reply(int sender_ip){int i;int me;me=', 'int net_arp_reply(int sender_ip){int i;int me;netstat_increment(4);me=')
change('src/main.c','int net_icmp_reply(int iplen){int i;int iclen;int c;int me;int src;me=', 'int net_icmp_reply(int iplen){int i;int iclen;int c;int me;int src;netstat_increment(10);me=')
change('src/main.c','int net_icmp_request(int target,int mac){int i;int c;int me;me=', 'int net_icmp_request(int target,int mac){int i;int c;int me;netstat_increment(10);me=')
change('src/main.c','if(net_bit(st,4)==0)return 0;n=t32_net_read32(0x90005010);if(n<14){net_ack();return 0;}',
       'if(net_bit(st,4)==0)return 0;netstat_increment(0);n=t32_net_read32(0x90005010);if(n<14){netstat_increment(2);net_ack();return 0;}')
change('src/main.c','if(et==2054){if(n>=42){op=', 'if(et==2054){netstat_increment(3);if(n>=42){op=')
change('src/main.c','if(net_rx8(23)==1){if(net_rx8(34)==8)', 'if(net_rx8(23)==1){netstat_increment(9);if(net_rx8(34)==8)')
change('src/main.c','net_ack();return 1;}net_ack();return 1;}\nint net_icmp_request',
       'net_ack();return 1;}netstat_increment(2);net_ack();return 1;}\nint net_icmp_request')
change('kernel/udp.c','return udp_deliver(dst,dport,src,sport);','netstat_increment(5);\n return udp_deliver(dst,dport,src,sport);')
change('kernel/udp.c','if(udp_port(i)==dport)return udp_store(i,src,sport,dport);',
       '{if(udp_port(i)==dport){netstat_increment(7);return udp_store(i,src,sport,dport);}}')
change('kernel/udp.c',' return -111;\n}', ' netstat_increment(8);return -111;\n}')
change('kernel/udp.c','slot=process_current_slot();sport=udp_port(slot);if(sport==0)return -22;',
       'slot=process_current_slot();sport=udp_port(slot);if(sport==0)return -22;netstat_increment(6);')
change('kernel/udp.c','if(net_arp_find(next,mac)==0){net_arp_request(next);',
       'if(net_arp_find(next,mac)==0){netstat_increment(11);net_arp_request(next);')
change('src/start.s','.extern blackjack_sys_udp_recv','.extern blackjack_sys_udp_recv\n.extern blackjack_sys_netstat')
change('src/start.s','    jz r9, blackjack_svc_udp_recv\n    jmp  blackjack_svc_bad',
       '    jz r9, blackjack_svc_udp_recv\n    mov r9, r8\n    subi r9, r9, 36\n    jz r9, blackjack_svc_netstat\n    jmp  blackjack_svc_bad')
change('src/start.s','blackjack_svc_udp_recv:\n    mov r0, r1\n    call blackjack_sys_udp_recv\n    jmp blackjack_svc_return',
       'blackjack_svc_udp_recv:\n    mov r0, r1\n    call blackjack_sys_udp_recv\n    jmp blackjack_svc_return\nblackjack_svc_netstat:\n    mov r0, r1\n    call blackjack_sys_netstat\n    jmp blackjack_svc_return')
p=Path('O:/t32/runtime/libt32/src/io/blackjack_extra.s')
s=p.read_text()
if '.global blackjack_netstat' not in s:
 p.write_text(s+'''
.global blackjack_netstat
blackjack_netstat:
    mov r1, r0
    movi r0, 36
    svc
    ret
''')
change('dev/disk-common.script','lcp build/netdev.bin /usr/local/bin/netdev',
       'lcp build/netdev.bin /usr/local/bin/netdev\nlcp build/netstat.bin /usr/bin/netstat')
change('Makefile','network: | $(BUILD)\n\t$(PYTHON) $(DEV)/build-network-tools.py',
       'network: | $(BUILD)\n\t$(PYTHON) $(DEV)/build-network-tools.py\n\tt32-cc --blackjack apps/netstat/main.c -o build/netstat.bin')
print('installed kernel counters, syscall 36, runtime wrapper, and netstat image build')

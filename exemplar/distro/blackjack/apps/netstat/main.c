/* Kernel interface counters, syscall 36. */
extern int blackjack_netstat(int output);
extern int blackjack_write(int fd,char *buffer,int length);
extern int blackjack_peek(int address);
int printtext(int s){int n;n=0;while(blackjack_peek(s+n)!=0)n=n+1;return blackjack_write(1,s,n);}
int number(int v){char b[16];int i;int j;int digit;i=0;
 if(v==0){printtext("0");return 0;}
 if(v<0){printtext("-");v=0-v;}
 while(v>0){digit=v%10;b[i]=48+digit;i=i+1;v=v/10;}
 j=i;while(j>0){j=j-1;blackjack_write(1,b+j,1);}return 0;
}
int line(int name,int n){printtext(name);number(n);printtext("\n");return 0;}
int main(void){int counts[12];int rc;
 rc=blackjack_netstat(counts);
 if(rc<0){printtext("netstat: kernel counters unavailable\n");return 1;}
 printtext("eth0: T3N1 counters (since boot)\n");
 line("  RX packets:      ",counts[0]);
 line("  TX packets:      ",counts[1]);
 line("  RX dropped:      ",counts[2]);
 line("  ARP received:    ",counts[3]);
 line("  ARP transmitted: ",counts[4]);
 line("  ARP misses:      ",counts[11]);
 line("  UDP received:    ",counts[5]);
 line("  UDP transmitted: ",counts[6]);
 line("  UDP delivered:   ",counts[7]);
 line("  UDP dropped:     ",counts[8]);
 line("  ICMP received:   ",counts[9]);
 line("  ICMP sent:       ",counts[10]);
 return 0;
}

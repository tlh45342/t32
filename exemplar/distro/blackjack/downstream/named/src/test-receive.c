/* One-shot UDP infrastructure diagnostic for BLACKJACK/T32.
 * Packet words: destination IP, destination port, source IP, source port,
 * payload length, then bytes. Shared CRT0 provides entry point.
 */
extern int blackjack_udp_bind(int port);
extern int blackjack_udp_send(int packet);
extern int blackjack_udp_recv(int packet);
extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_yield(void);
extern int blackjack_now(void);
extern int blackjack_poke(int address,int value);
extern int blackjack_peek(int address);
int say(int s){int i;i=0;while(blackjack_peek(s+i)!=0)i=i+1;return blackjack_write(1,s,i);}
int number(int n){char b[16];char c;int i;int j;i=0;if(n<0){say("-");n=0-n;}while((n>0)+(i==0)){b[i]=48+n%10;n=n/10;i=i+1;}j=0;while(j<i/2){c=b[j];b[j]=b[i-j-1];b[i-j-1]=c;j=j+1;}return blackjack_write(1,b,i);}
int dump(int packet,int len){int i;int b;int ch[2];i=0;while(i<len){b=blackjack_peek(packet+20+i);if(b>=32){if(b<=126){ch[0]=b;blackjack_write(1,ch,1);}else say(".");}else say(".");i=i+1;}say("\n");return i;}
int main(void){int packet[140];int base;int rc;int start;int len;int i;int polls;
 base=packet;say("test-receive: binding UDP 40555\n");
 rc=blackjack_udp_bind(40555);if(rc<0){say("test-receive: bind error ");number(rc);say("\n");return 1;}
 say("test-receive: waiting for ONE datagram\n");
 start=blackjack_now();polls=0;
 while(blackjack_now()<start+3000){rc=blackjack_udp_recv(base);polls=polls+1;
 if(polls==1){say("test-receive: first recv result ");number(rc);say("\n");}
 if(polls==10000){say("test-receive: 10000 polls, latest rc ");number(rc);say("\n");}
 if(rc==-11){blackjack_yield();if(polls==1)say("test-receive: resumed after first yield\n");continue;}break;}
 say("test-receive: polls ");number(polls);say(" final rc ");number(rc);say("\n");
 if(rc<0){say("test-receive: recv error/timeout ");number(rc);say("\n");return 2;}
 len=rc;say("test-receive: received ");number(len);say(" bytes from ");
 number(packet[2]);say(":");number(packet[3]);say("\n");
 say("test-receive: payload = ");dump(base,len);
 packet[0]=packet[2];packet[1]=packet[3];packet[4]=len;
 say("test-receive: echoing ");number(len);say(" bytes\n");
 rc=blackjack_udp_send(base);
 say("test-receive: send result ");number(rc);say("\n");
 if(rc<0)return 3;
 say("test-receive: PASS (echo submitted)\n");return 0;
}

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
int main(void){int packet[140];int base;int rc;int start;int i;char payload[20];
 base=packet;packet[0]=167772161;packet[1]=40555;packet[2]=0;packet[3]=0;
 payload[0]=84;payload[1]=51;payload[2]=50;payload[3]=45;payload[4]=85;
 payload[5]=68;payload[6]=80;payload[7]=45;payload[8]=80;payload[9]=73;
 payload[10]=78;payload[11]=71;payload[12]=33;
 packet[4]=13;
 i=0;while(i<13){blackjack_poke(base+20+i,payload[i]);i=i+1;}
 say("test-send: binding UDP 40556\n");
 rc=blackjack_udp_bind(40556);if(rc<0){say("test-send: bind error ");number(rc);say("\n");return 1;}
 say("test-send: sending 13 bytes to 10.0.0.1:40555\n");
 rc=blackjack_udp_send(base);say("test-send: send result ");number(rc);say("\n");
 if(rc<0)return 2;
 say("test-send: awaiting ONE echo\n");
 start=blackjack_now();rc=-11;
 while(blackjack_now()<start+3000){rc=blackjack_udp_recv(base);if(rc==-11){blackjack_yield();continue;}break;}
 if(rc<0){say("test-send: receive error/timeout ");number(rc);say("\n");return 3;}
 say("test-send: received ");number(rc);say(" bytes\n");
 say("test-send: payload = ");dump(base,rc);
 if(rc!=13){say("test-send: FAIL length\n");return 4;}
 i=0;while(i<13){if(blackjack_peek(base+20+i)!=payload[i]){say("test-send: FAIL payload mismatch\n");return 5;}i=i+1;}
 say("test-send: PASS (echo verified)\n");return 0;
}

/* TCP client diagnostic; requires TCP transport syscalls. Shared CRT0. */
extern int blackjack_tcp_connect(int ip,int port,int localport);
extern int blackjack_tcp_send(int buffer,int length);
extern int blackjack_tcp_recv(int buffer,int length);
extern int blackjack_tcp_close(void);
extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_yield(void);
extern int blackjack_now(void);
extern int blackjack_peek(int addr);
extern int blackjack_poke(int addr,int value);
int say(int s){int n;n=0;while(blackjack_peek(s+n)!=0)n=n+1;return blackjack_write(1,s,n);}

int main(void){
 int buf[64];int p;int rc;int start;int i;
 p=buf;say("tcp-send: connecting\n");
 rc=blackjack_tcp_connect(167772161,40557,40558);
 if(rc<0){say("tcp-send: connect failed\n");return 1;}
 i=0;while(i<8){blackjack_poke(p+i,blackjack_peek("TCP-PING"+i));i=i+1;}
 rc=blackjack_tcp_send(p,8);
 if(rc!=8){say("tcp-send: send failed\n");blackjack_tcp_close();return 2;}
 start=blackjack_now();rc=-11;
 while(blackjack_now()<start+3000){
  rc=blackjack_tcp_recv(p,64);
  if(rc==-11){blackjack_yield();continue;}break;
 }
 if(rc!=8){say("tcp-send: receive failed\n");blackjack_tcp_close();return 3;}
 i=0;while(i<8){if(blackjack_peek(p+i)!=blackjack_peek("TCP-PING"+i)){say("tcp-send: mismatch\n");blackjack_tcp_close();return 4;}i=i+1;}
 blackjack_tcp_close();say("tcp-send: PASS\n");return 0;
}

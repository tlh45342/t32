/* TCP echo server diagnostic; requires TCP transport syscalls. Shared CRT0. */
extern int blackjack_tcp_listen(int port);
extern int blackjack_tcp_accept(void);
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
 int buf[64];int p;int rc;int start;
 p=buf;say("tcp-receive: listening on 40557\n");
 rc=blackjack_tcp_listen(40557);
 if(rc<0){say("tcp-receive: listen failed\n");return 1;}
 start=blackjack_now();rc=-11;
 while(blackjack_now()<start+3000){rc=blackjack_tcp_accept();if(rc==-11){blackjack_yield();continue;}break;}
 if(rc<0){say("tcp-receive: accept failed\n");return 2;}
 start=blackjack_now();rc=-11;
 while(blackjack_now()<start+3000){rc=blackjack_tcp_recv(p,64);if(rc==-11){blackjack_yield();continue;}break;}
 if(rc!=8){say("tcp-receive: receive failed\n");blackjack_tcp_close();return 3;}
 rc=blackjack_tcp_send(p,8);
 if(rc!=8){say("tcp-receive: echo failed\n");blackjack_tcp_close();return 4;}
 blackjack_tcp_close();say("tcp-receive: PASS\n");return 0;
}

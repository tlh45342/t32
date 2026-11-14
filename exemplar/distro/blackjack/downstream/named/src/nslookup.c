/* BLACKJACK IPv4 DNS client: consult /etc/resolv.conf, query UDP port 53.
 * Prints selected DNS server before the A-record result.
 */
extern int blackjack_getargs(char *buf,int cap);
extern int blackjack_open(char *path,int flags);
extern int blackjack_read(int fd,char *buf,int len);
extern int blackjack_close(int fd);
extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_udp_bind(int port);
extern int blackjack_udp_send(int packet);
extern int blackjack_udp_recv(int packet);
extern int blackjack_yield(void);
extern int blackjack_now(void);
extern int blackjack_peek(int address);
extern int blackjack_poke(int address,int value);
int strlength(int p){int n;n=0;while(blackjack_peek(p+n)!=0)n=n+1;return n;}
int parseip(int s){int i;int part;int oct;int ip;int digit;int c;i=0;part=0;ip=0;
 while(part<4){oct=0;digit=0;
 while(1){c=blackjack_peek(s+i);if((c==0)+(c==46)+(c==10)+(c==32))break;
 if(c<48)return -1;if(c>57)return -1;
 oct=oct*10+c-48;if(oct>255)return -1;digit=digit+1;i=i+1;}
 if(digit==0)return -1;ip=ip*256+oct;part=part+1;
 if(part<4){if(blackjack_peek(s+i)!=46)return -1;i=i+1;}}
 return ip;
}
int writebyte(int p,int value){return blackjack_poke(p,value);}
int printoctet(int n){char b[4];int p;p=0;
 if(n>=100){b[p]=48+n/100;p=p+1;n=n%100;}
 if((p!=0)+(n>=10)){b[p]=48+n/10;p=p+1;n=n%10;}
 b[p]=48+n;p=p+1;return blackjack_write(1,b,p);
}
int main(void){char args[256];char host[128];char server[64];char line[128];char ch[2];int packet[140];int i;int j;int n;int fd;int got;int addr;int base;int p;int label;int c;int rc;int start;int qend;int elapsed;int rlen;int count;int answer;int found;
 blackjack_getargs(args,256);i=0;while((args[i]!=0)*(args[i]!=32))i=i+1;
 while(args[i]==32)i=i+1;j=0;
 while((args[i]!=0)*(args[i]!=32)*(j<126)){host[j]=args[i];j=j+1;i=i+1;}host[j]=0;
 if(j==0){blackjack_write(1,"usage: nslookup HOST\n",21);return 1;}
 fd=blackjack_open("/etc/resolv.conf",0);if(fd<0){blackjack_write(1,"nslookup: no resolv.conf\n",25);return 1;}
 got=0;j=0;
 while(1){rc=blackjack_read(fd,ch,1);if(rc==-11){blackjack_yield();continue;}
 if(rc<=0)break;
 if(ch[0]==10){line[j]=0;j=0;
 if((line[0]==110)*(line[1]==97)*(line[2]==109)*(line[3]==101)){
 i=10;while(line[i]==32)i=i+1;p=0;
 while((line[i]!=0)*(line[i]!=32)*(p<63)){server[p]=line[i];p=p+1;i=i+1;}
 server[p]=0;got=1;break;}}
 else if(j<126){line[j]=ch[0];j=j+1;}}
 blackjack_close(fd);
 if(got==0){blackjack_write(1,"nslookup: no nameserver\n",24);return 1;}
 addr=parseip(server);if(addr==-1){blackjack_write(1,"nslookup: invalid nameserver\n",29);return 1;}
 blackjack_write(1,"Server:  ",9);blackjack_write(1,server,strlength(server));
 blackjack_write(1,"\nAddress: ",10);blackjack_write(1,server,strlength(server));
 blackjack_write(1,"\n\n",2);
 base=packet;packet[0]=addr;packet[1]=53;packet[2]=0;packet[3]=0;
 p=base+20;writebyte(p,18);writebyte(p+1,52);
 writebyte(p+2,1);writebyte(p+3,0);
 writebyte(p+4,0);writebyte(p+5,1);
 i=6;while(i<12){writebyte(p+i,0);i=i+1;}
 i=0;qend=12;
 while(host[i]!=0){label=qend;qend=qend+1;j=0;
 while((host[i]!=0)*(host[i]!=46)){if(j>=63)return 1;
 writebyte(p+qend,host[i]);qend=qend+1;j=j+1;i=i+1;}
 writebyte(p+label,j);if(host[i]==46)i=i+1;}
 writebyte(p+qend,0);qend=qend+1;
 writebyte(p+qend,0);qend=qend+1;writebyte(p+qend,1);qend=qend+1;
 writebyte(p+qend,0);qend=qend+1;writebyte(p+qend,1);qend=qend+1;
 packet[4]=qend;
 rc=blackjack_udp_bind(40053);if(rc<0){blackjack_write(1,"nslookup: bind failed\n",22);return 1;}
 rc=blackjack_udp_send(base);if(rc<0){blackjack_write(1,"nslookup: send failed\n",22);return 1;}
 start=blackjack_now();rlen=-11;
 while(blackjack_now()<start+5){rlen=blackjack_udp_recv(base);
 if(rlen==-11){blackjack_yield();continue;}break;}
 if(rlen<0){blackjack_write(1,"nslookup: timeout\n",18);return 1;}
 if(rlen<12){blackjack_write(1,"nslookup: bad response\n",23);return 1;}
 if((blackjack_peek(p)!=18)+(blackjack_peek(p+1)!=52)){blackjack_write(1,"nslookup: transaction mismatch\n",31);return 1;}
 answer=blackjack_peek(p+6)*256+blackjack_peek(p+7);
 if(answer==0){blackjack_write(1,"nslookup: no A record\n",22);return 1;}
 i=12;while(i<rlen){c=blackjack_peek(p+i);i=i+1;if(c==0)break;
 if(c>63)return 1;i=i+c;}
 i=i+4;if(i+16>rlen)return 1;
 if(blackjack_peek(p+i)!=192)return 1;i=i+2;
 if((blackjack_peek(p+i)!=0)+(blackjack_peek(p+i+1)!=1))return 1;
 i=i+8;if(blackjack_peek(p+i)!=0)return 1;
 if(blackjack_peek(p+i+1)!=4)return 1;i=i+2;
 blackjack_write(1,"Name:    ",9);blackjack_write(1,host,strlength(host));
 blackjack_write(1,"\nAddress: ",10);
 j=0;while(j<4){printoctet(blackjack_peek(p+i+j));
 if(j<3)blackjack_write(1,".",1);j=j+1;}
 blackjack_write(1,"\n",1);return 0;
}

/* BLACKJACK authoritative DNS server: all configured zones, IN A only.
 * Config: zone DOMAIN /etc/named/zones/FILE. No command line arguments.
 * The process stays resident and services UDP datagrams on port 53.
 */
extern int blackjack_open(char *path,int flags);
extern int blackjack_read(int fd,char *buf,int n);
extern int blackjack_close(int fd);
extern int blackjack_write(int fd,char *buf,int n);
extern int blackjack_udp_bind(int port);
extern int blackjack_udp_send(int packet);
extern int blackjack_udp_recv(int packet);
extern int blackjack_yield(void);
extern int blackjack_peek(int address);
extern int blackjack_poke(int address,int value);

int dns_length(int ptr){int n;n=0;while(blackjack_peek(ptr+n)!=0)n=n+1;return n;}
int dns_line(int fd,int ptr,int cap){char c[2];int n;int r;n=0;
 while(1){r=blackjack_read(fd,c,1);if(r==-11){blackjack_yield();continue;}
 if(r<0)return -1;if(r==0){if(n==0)return 0;break;}
 if(c[0]==13)continue;if(c[0]==10)break;
 if(n>=cap-1)return -2;blackjack_poke(ptr+n,c[0]);n=n+1;}
 blackjack_poke(ptr+n,0);if(n==0)return -3;return n;
}
int dns_word(int src,int start,int dst,int cap){int i;int j;int c;i=start;j=0;
 while((blackjack_peek(src+i)==32)+(blackjack_peek(src+i)==9))i=i+1;
 while(j<cap-1){c=blackjack_peek(src+i);if((c==0)+(c==32)+(c==9))break;
 blackjack_poke(dst+j,c);i=i+1;j=j+1;}
 blackjack_poke(dst+j,0);return i;
}
int dns_lower(int c){if(c>=65){if(c<=90)return c+32;}return c;}
/* Return response length, or zero for malformed, unsupported, or absent A. */
int dns_answer(int payload,int len,int records,int size){char name[128];int i;int j;int p;int n;int label;int qend;int pos;int match;int start;int octet;int digit;int a;int k;int c;
 if(len<17)return 0;if(blackjack_peek(payload+4)!=0)return 0;
 if(blackjack_peek(payload+5)!=1)return 0;
 i=12;n=0;
 while(i<len){label=blackjack_peek(payload+i);i=i+1;if(label==0)break;
 if(label>63)return 0;if(i+label>len)return 0;
 if(n!=0){if(n>=126)return 0;name[n]=46;n=n+1;}
 j=0;while(j<label){if(n>=126)return 0;name[n]=dns_lower(blackjack_peek(payload+i));n=n+1;i=i+1;j=j+1;}}
 name[n]=0;if(i+4>len)return 0;
 if(blackjack_peek(payload+i)!=0)return 0;
 if(blackjack_peek(payload+i+1)!=1)return 0;
 if(blackjack_peek(payload+i+2)!=0)return 0;
 if(blackjack_peek(payload+i+3)!=1)return 0;
 qend=i+4;pos=0;
 while(pos<size){start=pos;match=1;j=0;
 while(pos<size){c=blackjack_peek(records+pos);if((c==32)+(c==10))break;
 if(j>=n)match=0;else if(dns_lower(c)!=name[j])match=0;
 pos=pos+1;j=j+1;}
 if(j!=n)match=0;
 if(match){pos=pos+1;
 blackjack_poke(payload+2,132);blackjack_poke(payload+3,0);
 blackjack_poke(payload+6,0);blackjack_poke(payload+7,1);
 blackjack_poke(payload+8,0);blackjack_poke(payload+9,0);
 blackjack_poke(payload+10,0);blackjack_poke(payload+11,0);
 p=qend;blackjack_poke(payload+p,192);p=p+1;
 blackjack_poke(payload+p,12);p=p+1;
 blackjack_poke(payload+p,0);p=p+1;blackjack_poke(payload+p,1);p=p+1;
 blackjack_poke(payload+p,0);p=p+1;blackjack_poke(payload+p,1);p=p+1;
 blackjack_poke(payload+p,0);p=p+1;blackjack_poke(payload+p,0);p=p+1;
 blackjack_poke(payload+p,14);p=p+1;blackjack_poke(payload+p,16);p=p+1;
 blackjack_poke(payload+p,0);p=p+1;blackjack_poke(payload+p,4);p=p+1;
 k=0;while(k<4){octet=0;digit=0;
 while(pos<size){c=blackjack_peek(records+pos);if((c==46)+(c==10)+(c==0))break;
 if(c<48)return 0;if(c>57)return 0;
 octet=octet*10+c-48;if(octet>255)return 0;pos=pos+1;digit=digit+1;}
 if(digit==0)return 0;blackjack_poke(payload+p,octet);p=p+1;k=k+1;
 if(k<4){if(blackjack_peek(records+pos)!=46)return 0;pos=pos+1;}}
 return p;}
 while(pos<size){if(blackjack_peek(records+pos)==10)break;pos=pos+1;}pos=pos+1;}
 return 0-qend;
}
int main(void){char confline[256];char zoneline[256];char domain[128];char path[192];char owner[128];char ttl[32];char klass[16];char typ[16];char ip[32];char records[4096];int packet[140];int cfg;int zfd;int n;int i;int j;int p;int q;int end;int count;int loaded;int rc;int base;int reply;int attempts;
 cfg=blackjack_open("/etc/named/named.conf",0);
 if(cfg<0){blackjack_write(1,"named: missing named.conf\n",26);return 1;}
 count=0;loaded=0;
 while(1){n=dns_line(cfg,confline,256);if(n==0)break;if(n==-3)continue;if(n<0)return 1;
 i=0;while(confline[i]==32)i=i+1;
 if((confline[i]==0)+(confline[i]==59)+(confline[i]==35))continue;
 if(confline[i]!=122)return 1;if(confline[i+1]!=111)return 1;
 i=i+4;i=dns_word(confline,i,domain,128);
 i=dns_word(confline,i,path,192);
 zfd=blackjack_open(path,0);if(zfd<0){blackjack_write(1,"named: zone open failed\n",24);return 1;}
 while(1){n=dns_line(zfd,zoneline,256);if(n==0)break;if(n==-3)continue;if(n<0)return 1;
 i=0;while(zoneline[i]==32)i=i+1;
 if((zoneline[i]==0)+(zoneline[i]==59)+(zoneline[i]==36)+(zoneline[i]==35))continue;
 i=dns_word(zoneline,i,owner,128);
 i=dns_word(zoneline,i,ttl,32);
 i=dns_word(zoneline,i,klass,16);
 i=dns_word(zoneline,i,typ,16);
 i=dns_word(zoneline,i,ip,32);
 if((klass[0]!=73)+(klass[1]!=78)+(typ[0]!=65)+(typ[1]!=0))continue;
 if(owner[0]==64){j=0;while(domain[j]!=0){if(count>=4000)return 1;records[count]=domain[j];count=count+1;j=j+1;}}
 else{j=0;while(owner[j]!=0){if(count>=4000)return 1;records[count]=owner[j];count=count+1;j=j+1;}
 if(count>=4000)return 1;records[count]=46;count=count+1;
 j=0;while(domain[j]!=0){if(count>=4000)return 1;records[count]=domain[j];count=count+1;j=j+1;}}
 if(count>=4000)return 1;records[count]=32;count=count+1;
 j=0;while(ip[j]!=0){if(count>=4000)return 1;records[count]=ip[j];count=count+1;j=j+1;}
 if(count>=4000)return 1;records[count]=10;count=count+1;
 }
 blackjack_close(zfd);loaded=loaded+1;
 blackjack_write(1,"named: loaded ",14);
 blackjack_write(1,domain,dns_length(domain));blackjack_write(1,"\n",1);
 }
 blackjack_close(cfg);
 if((loaded==0)+(count==0)){blackjack_write(1,"named: no A records\n",20);return 1;}
 rc=blackjack_udp_bind(53);if(rc<0){blackjack_write(1,"named: UDP bind failed\n",23);return 1;}
 blackjack_write(1,"named: listening UDP 53\n",24);
 base=packet;
 while(1){rc=blackjack_udp_recv(base);
 if(rc==-11){blackjack_yield();continue;}
 if(rc<0){blackjack_yield();continue;}
 reply=dns_answer(base+20,rc,records,count);
 if(reply<0){reply=0-reply;blackjack_poke(base+22,132);blackjack_poke(base+23,3);
 blackjack_poke(base+26,0);blackjack_poke(base+27,0);}
 if(reply>0){packet[0]=packet[2];packet[1]=packet[3];packet[4]=reply;
 blackjack_udp_send(base);}
 }
 return 0;
}

/* T32 adaptation of O:/local/util-linux/hexdump/src/hexdump.c. */
extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_read(int fd,char *buf,int len);
extern int blackjack_open(char *path,int flags);
extern int blackjack_close(int fd);
extern int blackjack_getargs(char *buf,int len);

int hexdigit(int v,int upper){char c;v=v%16;if(v<10)c=48+v;else if(upper)c=65+v-10;else c=97+v-10;return blackjack_write(1,&c,1);}
int hexbyte(int v,int upper){hexdigit(v/16,upper);hexdigit(v,upper);return 0;}
int power16(int n){int x=1;while(n>0){x=x*16;n=n-1;}return x;}
int offset(int v){int shift=28;while(shift>=0){hexdigit((v/power16(shift/4))%16,0);shift=shift-4;}blackjack_write(1,": ",2);return 0;}
int decimal_offset(int v){char b[12];int i=0;int j;int n=v;if(n==0){b[i]=48;i=i+1;}while(n>0){b[i]=48+n%10;i=i+1;n=n/10;}j=i;while(j<8){blackjack_write(1,"0",1);j=j+1;}while(i>0){i=i-1;blackjack_write(1,b+i,1);}blackjack_write(1,": ",2);return 0;}
int digit(int c){return (c>=48)*(c<=57);}
int main(void){char arg[256];char path[192];char buf[64];int i=0;int j=0;int fd;int n;int k;int pos=0;int limit=0;int skip=0;int plain=0;int upper=0;int used=0;int kind;int c;int width=16;int decimal=0;
 blackjack_getargs(arg,256);while((arg[i]!=0)*(arg[i]!=32))i=i+1;
 while(arg[i]){while(arg[i]==32)i=i+1;if(arg[i]==0)break;if((arg[i]==45)*(arg[i+1]==112)){plain=1;i=i+2;continue;}if((arg[i]==45)*(arg[i+1]==85)){upper=1;i=i+2;continue;}if((arg[i]==45)*(arg[i+1]==100)){decimal=1;i=i+2;continue;}
 if((arg[i]==45)*((arg[i+1]==110)+(arg[i+1]==115)+(arg[i+1]==119))){kind=arg[i+1];i=i+2;while(arg[i]==32)i=i+1;n=0;while(digit(arg[i])){n=n*10+arg[i]-48;i=i+1;}if(kind==110)limit=n;else if(kind==115)skip=n;else {if((n<1)+(n>64)){blackjack_write(2,"hexdump: invalid width\n",23);return 1;}width=n;}continue;}
 j=0;while((arg[i]!=0)*(arg[i]!=32)*(j<191)){path[j]=arg[i];j=j+1;i=i+1;}path[j]=0;break;}
 fd=0;if((j>0)*((j!=1)+(path[0]!=45)))fd=blackjack_open(path,0);if(fd<0){blackjack_write(1,"hexdump: cannot open file\n",26);return 1;}
 while(skip>0){n=blackjack_read(fd,buf,1);if(n==-11)continue;if(n<=0)break;skip=skip-1;pos=pos+1;}
 while(1){if((limit>0)*(used>=limit))break;n=blackjack_read(fd,buf,width);if(n==-11)continue;if(n<0){blackjack_write(1,"hexdump: read failed\n",21);return 1;}if(n==0)break;if((limit>0)*(n>limit-used))n=limit-used;
 if(plain==0){if(decimal)decimal_offset(pos);else offset(pos);}for(k=0;k<n;k=k+1){hexbyte(buf[k],upper);if(plain==0)blackjack_write(1," ",1);}
 if(plain==0){for(k=n;k<width;k=k+1)blackjack_write(1,"   ",3);blackjack_write(1," | ",3);for(k=0;k<n;k=k+1){c=buf[k];if((c<32)+(c>126))c=46;blackjack_write(1,&c,1);} }
 blackjack_write(1,"\n",1);pos=pos+n;used=used+n;}
 if(fd!=0)blackjack_close(fd);return 0;
}

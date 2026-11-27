/* T32 adaptation of O:/local/coreutil/src/wc/wc.c: stream counts via Blackjack fd ABI. */
extern int blackjack_write(int fd,char *buf,int len);
extern int blackjack_read(int fd,char *buf,int len);
extern int blackjack_open(char *path,int flags);
extern int blackjack_close(int fd);
extern int blackjack_getargs(char *buf,int len);

int number(int v){char b[16];int n=0;int i=0;if(v==0){b[n]=48;n=n+1;}while(v>0){b[n]=48+v%10;n=n+1;v=v/10;}while(n>0){n=n-1;blackjack_write(1,b+n,1);}return 0;}
int white(int c){return (c==32)+(c==9)+(c==10)+(c==13)+(c==11)+(c==12);}
int main(void){
 char arg[256];char path[192];char buf[256];int i=0;int j;int k;int fd;int n;int l;int w;int b;int inword;int sl=0;int sw=0;int sc=0;int tl=0;int tw=0;int tb=0;int files=0;int errors=0;int options=1;int start;int end;
 blackjack_getargs(arg,256);while((arg[i]!=0)*(arg[i]!=32))i=i+1;
 while(1){while(arg[i]==32)i=i+1;if((arg[i]==0)*(files>0))break;
 j=0;while((arg[i]!=0)*(arg[i]!=32)*(j<191)){path[j]=arg[i];j=j+1;i=i+1;}path[j]=0;
 if((options!=0)*(j==2)*(path[0]==45)*(path[1]==45)){options=0;continue;}
 if((options!=0)*(j>1)*(path[0]==45)){k=1;while(k<j){if(path[k]==108)sl=1;else if(path[k]==119)sw=1;else if(path[k]==99)sc=1;else{blackjack_write(2,"wc: invalid option\n",19);return 1;}k=k+1;}continue;}
 if(sl+sw+sc==0){sl=1;sw=1;sc=1;}
 fd=0;if((j>0)*((j!=1)+(path[0]!=45)))fd=blackjack_open(path,0);
 if(fd<0){blackjack_write(2,"wc: cannot open file\n",21);errors=errors+1;files=files+1;continue;}
 l=0;w=0;b=0;inword=0;
 while(1){n=blackjack_read(fd,buf,256);if(n==-11)continue;if(n<0){blackjack_write(2,"wc: read failed\n",16);errors=errors+1;break;}if(n==0)break;
 for(k=0;k<n;k=k+1){b=b+1;if(buf[k]==10)l=l+1;if(white(buf[k]))inword=0;else if(inword==0){w=w+1;inword=1;}}}
 if(fd!=0)blackjack_close(fd);tl=tl+l;tw=tw+w;tb=tb+b;
 if(sl){number(l);blackjack_write(1," ",1);}if(sw){number(w);blackjack_write(1," ",1);}if(sc){number(b);blackjack_write(1," ",1);}if(j>0)blackjack_write(1,path,j);blackjack_write(1,"\n",1);
 files=files+1;if(arg[i]==0)break;
 }
 if(files>1){if(sl){number(tl);blackjack_write(1," ",1);}if(sw){number(tw);blackjack_write(1," ",1);}if(sc){number(tb);blackjack_write(1," ",1);}blackjack_write(1,"total\n",6);}
 if(errors>0)return 1;return 0;
}

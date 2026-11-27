#include <fcntl.h>
#include <unistd.h>

static int slen(const char *s){int n;n=0;while(s[n])n=n+1;return n;}
static void err(const char *s){write(2,s,slen(s));}

int main(int argc,char **argv){
    char buf[512];
    int in;
    int out;
    int n;
    int w;
    if(argc!=3){err("usage: cp SOURCE DEST\r\n");return 1;}
    in=open(argv[1],O_RDONLY);
    if(in<0){err("cp: cannot open source: ");err(argv[1]);err("\r\n");return 1;}
    out=open(argv[2],O_WRONLY);
    if(out<0) out=creat(argv[2],0644);
    if(out<0){err("cp: cannot create destination: ");err(argv[2]);err("\r\n");close(in);return 1;}
    n=read(in,buf,512);
    while(n>0){
        w=write(out,buf,n);
        if(w!=n){err("cp: write failed\r\n");close(in);close(out);return 1;}
        n=read(in,buf,512);
    }
    close(in);
    close(out);
    if(n<0){err("cp: read failed\r\n");return 1;}
    return 0;
}

/* LS-01: native x86-64 port based on O:\\local\\coreutil\\src\\ls.c.
 * Uses getdents64, not the T32-specific blackjack_getdents record. */
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <string.h>
static void put(const char *s){write(1,s,strlen(s));}
/* -x: across-row columns, sized to the longest name in each batch.
 * Keep storage bounded for the bootstrap userland stack. */
#define LS_BATCH 32
#define LS_NAME 64
static void spaces(unsigned n){while(n--)write(1," ",1);}
static void row_batch(char names[LS_BATCH][LS_NAME],unsigned count,unsigned widest){
 unsigned width=widest+2,cols=80/width;
 if(!cols)cols=1;
 for(unsigned i=0;i<count;i++){
  unsigned len=(unsigned)strlen(names[i]);
  put(names[i]);
  if(i+1==count||((i+1)%cols)==0)put("\n");
  else spaces(width>len?width-len:1);
 }
}

int main(int argc,char **argv,char **envp){
 (void)envp;
 int all=0,one=0,across=0;const char *path="."; /* Resolve against process CWD. */
 for(int i=1;i<argc;i++){
  if(argv[i][0]=='-'&&argv[i][1]){
   for(const char *p=argv[i]+1;*p;p++){
    if(*p=='a')all=1;
    else if(*p=='x')across=1;
    else if(*p=='1'||*p=='l')one=1;
    else {put("ls: unsupported option\n");return 2;}
   }
  }else path=argv[i];
 }
 int fd=open(path,O_RDONLY);
 if(fd<0){put("ls: cannot open directory\n");return 1;}
 char buf[512];unsigned columns=0;
 char names[LS_BATCH][LS_NAME];unsigned pending=0,widest=0;
 for(;;){
  long n=getdents64(fd,buf,sizeof(buf));
  if(n<0){put("ls: getdents64 failed\n");close(fd);return 1;}
  if(!n)break;
  for(long pos=0;pos<n;){
   struct linux_dirent64 *d=(struct linux_dirent64 *)(buf+pos);
   if(d->d_reclen<20||pos+d->d_reclen>n){put("ls: invalid dirent\n");close(fd);return 1;}
   if(all||d->d_name[0]!='.'){
    if(across&&!one){
     unsigned len=(unsigned)strlen(d->d_name);
     if(len>=LS_NAME){put("ls: name too long for -x\n");close(fd);return 1;}
     memcpy(names[pending],d->d_name,len+1);
     if(len>widest)widest=len;
     if(++pending==LS_BATCH){row_batch(names,pending,widest);pending=0;widest=0;}
    }else{
     put(d->d_name);
     if(one){put("\n");}
     else {put("  ");if(++columns%4==0)put("\n");}
    }
   }
   pos+=d->d_reclen;
  }
 }
 if(across&&!one&&pending)row_batch(names,pending,widest);
 if(!across&&!one&&columns%4)put("\n");
 close(fd);return 0;
}

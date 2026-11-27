/* Blackjack id: process credentials from kernel, names from /etc databases.
 * Supports id, -u, -un, -g, -gn, -G, -Gn and legacy -nu UID.
 * Kernel currently exposes one primary group; supplementary groups are not yet implemented.
 */
int open(char *path,int flags);
int read(int fd,char *buf,int count);
int close(int fd);
int write(int fd,char *buf,int count);
int getuid(void) { asm { mov ax,24
 int 0x60 } return; }
int geteuid(void) { asm { mov ax,49
 int 0x60 } return; }
int getgid(void) { asm { mov ax,47
 int 0x60 } return; }
int getegid(void) { asm { mov ax,50
 int 0x60 } return; }
char db[4096];
int streq(char *a,char *b){int i=0;while(a[i]&&b[i]&&a[i]==b[i])i=i+1;return a[i]==b[i];}
int put(char *s){int n=0;while(s[n])n=n+1;return write(1,s,n);}
void num(int v){char b[8];int n=0,i;if(v==0){put("0");return;}if(v<0){put("-");v=-v;}while(v&&n<7){b[n]='0'+v%10;v=v/10;n=n+1;}for(i=n-1;i>=0;i=i-1)write(1,b+i,1);}
int decimal(char *s){int i=0,v=0;if(!s[0])return -1;while(s[i]){if(s[i]<'0'||s[i]>'9')return -1;v=v*10+s[i]-'0';i=i+1;}return v;}
/* Return the name for an exact numeric UID/GID, or null. */
char *lookup(char *path,int wanted,int field){int fd,n,i=0,start,j,k,v,digits;fd=open(path,0);if(fd<0)return 0;n=read(fd,db,4095);close(fd);if(n<=0)return 0;db[n]=0;
 while(i<n){start=i;while(i<n&&db[i]!='\n'&&db[i]!='\r')i=i+1;
 j=start;while(j<i&&db[j]!=':')j=j+1;
 if(j<i){k=j+1;v=0;digits=0;
 /* passwd UID is field 3; group GID is field 3 (zero-based field 2). */
 while(k<i&&db[k]!=':')k=k+1;
 if(k<i){k=k+1;while(k<i&&db[k]>='0'&&db[k]<='9'){v=v*10+db[k]-'0';k=k+1;digits=digits+1;}
 if(digits&&k<i&&db[k]==':'&&v==wanted){db[j]=0;return db+start;}}
 }
 while(i<n&&(db[i]=='\n'||db[i]=='\r'))i=i+1;
 }return 0;}
void named(int id,char *path){char *name;num(id);name=lookup(path,id,2);if(name){put("(");put(name);put(")");}}
void named_only(int id,char *path){char *name=lookup(path,id,2);if(name)put(name);else num(id);}
int main(int argc,char **argv){int uid=getuid(),euid=geteuid(),gid=getgid(),egid=getegid(),target;char *a;
 if(argc==1){put("uid=");named(euid,"/etc/passwd");put(" gid=");named(egid,"/etc/group");put(" groups=");named(egid,"/etc/group");if(uid!=euid){put(" ruid=");num(uid);}if(gid!=egid){put(" rgid=");num(gid);}put("\r\n");return 0;}
 if(argc==2){a=argv[1];if(streq(a,"-u")){num(euid);}else if(streq(a,"-un")||streq(a,"-nu")){named_only(euid,"/etc/passwd");}else if(streq(a,"-g")||streq(a,"-G")){num(egid);}else if(streq(a,"-gn")||streq(a,"-ng")||streq(a,"-Gn")){named_only(egid,"/etc/group");}else {put("usage: id [-u|-un|-g|-gn|-G|-Gn|-nu UID]\r\n");return 2;}put("\r\n");return 0;}
 if(argc==3&&streq(argv[1],"-nu")){target=decimal(argv[2]);if(target<0)return 2;named_only(target,"/etc/passwd");put("\r\n");return 0;}
 put("usage: id [-u|-un|-g|-gn|-G|-Gn|-nu UID]\r\n");return 2;
}

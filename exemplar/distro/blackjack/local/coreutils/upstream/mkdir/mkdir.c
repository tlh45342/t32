#include <sys/stat.h>
#include <unistd.h>

static int slen(const char *s) { int n; n=0; while (s[n]) n=n+1; return n; }
static void err(const char *s) { write(2,s,slen(s)); }

int main(int argc, char **argv) {
    int i;
    int rc;
    if (argc < 2) {
        err("usage: mkdir DIRECTORY...\r\n");
        return 1;
    }
    rc=0;
    i=1;
    while (i < argc) {
        if (mkdir(argv[i],0755) < 0) {
            err("mkdir: cannot create directory: ");
            err(argv[i]);
            err("\r\n");
            rc=1;
        }
        i=i+1;
    }
    return rc;
}

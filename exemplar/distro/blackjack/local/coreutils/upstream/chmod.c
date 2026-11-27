#define _POSIX_C_SOURCE 200809L
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
int main(int argc, char **argv)
{
    char *end;
    unsigned long mode;
    int i, failed = 0;
    if (argc < 3) {
        fprintf(stderr, "usage: chmod OCTAL-MODE FILE...\n");
        return 1;
    }
    errno = 0;
    mode = strtoul(argv[1], &end, 8);
    if (errno || !argv[1][0] || *end || mode > 07777 ||
        argv[1][0] < '0' || argv[1][0] > '7') {
        fprintf(stderr, "chmod: invalid mode: %s\n", argv[1]);
        return 1;
    }
    for (i = 2; i < argc; ++i)
        if (chmod(argv[i], (mode_t)mode) < 0) {
            perror(argv[i]);
            failed = 1;
        }
    return failed;
}

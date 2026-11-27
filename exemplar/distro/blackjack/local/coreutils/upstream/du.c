
/*
 * du - Display directory disk usage
 *
 * Usage: du [path ...]
 */

#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <ftw.h>

static unsigned long long total_kb;

static int process_file(const char *path,
                        const struct stat *st,
                        int type,
                        struct FTW *ftw)
{
    (void)path;
    (void)type;
    (void)ftw;

    if (st)
        total_kb += ((unsigned long long)st->st_blocks + 1) / 2;

    return 0;
}

int main(int argc, char **argv)
{
    int i;
    int errors = 0;

    if (argc == 1) {
        argv[1] = ".";
        argc = 2;
    }

    for (i = 1; i < argc; i++) {

        total_kb = 0;

        if (nftw(argv[i], process_file, 32, FTW_PHYS) != 0) {
            perror(argv[i]);
            errors = 1;
            continue;
        }

        printf("%llu\t%s\n", total_kb, argv[i]);
    }

    return errors;
}

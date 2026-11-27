
/*
 * touch - Create files or update timestamps
 *
 * Usage: touch [-c] [-a] [-m] file ...
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <getopt.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>

int main(int argc, char **argv)
{
    int opt;
    int no_create = 0;
    int update_atime = 1;
    int update_mtime = 1;

    while ((opt = getopt(argc, argv, "cam")) != -1) {

        switch (opt) {
        case 'c':
            no_create = 1;
            break;

        case 'a':
            update_atime = 1;
            update_mtime = 0;
            break;

        case 'm':
            update_atime = 0;
            update_mtime = 1;
            break;

        default:
            fprintf(stderr, "Usage: touch [-c] [-a] [-m] file ...\n");
            return 1;
        }
    }

    if (optind == argc) {
        fprintf(stderr, "touch: missing file operand\n");
        return 1;
    }

    int errors = 0;

    for (int i = optind; i < argc; i++) {

        const char *path = argv[i];

        if (!no_create) {
            int fd = open(path, O_WRONLY | O_CREAT, 0666);

            if (fd < 0) {
                perror(path);
                errors = 1;
                continue;
            }

            close(fd);
        }

        struct timespec ts[2];

        ts[0].tv_sec = 0;
        ts[0].tv_nsec = update_atime ? UTIME_NOW : UTIME_OMIT;

        ts[1].tv_sec = 0;
        ts[1].tv_nsec = update_mtime ? UTIME_NOW : UTIME_OMIT;

        if (utimensat(AT_FDCWD, path, ts, 0) != 0) {

            if (no_create && errno == ENOENT)
                continue;

            perror(path);
            errors = 1;
        }
    }

    return errors;
}

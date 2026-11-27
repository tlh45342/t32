
/*
 * df - Display filesystem disk space usage
 *
 * Usage: df [path]
 */

#include <stdio.h>
#include <sys/statvfs.h>

int main(int argc, char **argv)
{
    struct statvfs s;
    const char *path = (argc > 1) ? argv[1] : ".";

    if (argc > 2) {
        fprintf(stderr, "Usage: df [path]\n");
        return 1;
    }

    if (statvfs(path, &s) != 0) {
        perror("df");
        return 1;
    }

    unsigned long long unit = s.f_frsize ? s.f_frsize : s.f_bsize;
    unsigned long long total = (unsigned long long)s.f_blocks * unit;
    unsigned long long free_space = (unsigned long long)s.f_bfree * unit;
    unsigned long long avail = (unsigned long long)s.f_bavail * unit;
    unsigned long long used = total - free_space;

    unsigned long long t = total / 1024;
    unsigned long long u = used / 1024;
    unsigned long long a = avail / 1024;

    unsigned long long pct = (t > 0) ? (u * 100 / t) : 0;

    printf("Filesystem      Size    Used   Avail Use%% Mounted on\n");
    printf("%-15s %5lluM %5lluM %5lluM %3llu%% %s\n",
           path, t / 1024, u / 1024, a / 1024, pct, path);

    return 0;
}

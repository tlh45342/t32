#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <stdio.h>
int main(int argc, char **argv)
{
    int i, failed = 0;
    if (argc < 2) {
        fprintf(stderr, "usage: rmdir DIRECTORY...\n");
        return 1;
    }
    for (i = 1; i < argc; ++i)
        if (rmdir(argv[i]) < 0) {
            perror(argv[i]);
            failed = 1;
        }
    return failed;
}

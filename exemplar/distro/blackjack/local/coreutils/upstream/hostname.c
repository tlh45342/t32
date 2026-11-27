#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <stdio.h>
#include <string.h>
int main(int argc, char **argv)
{
    char name[256];
    if (argc != 1) {
        fprintf(stderr, "usage: %s\n", argv[0]);
        return 1;
    }
    if (gethostname(name, sizeof name) < 0) {
        perror("hostname");
        return 1;
    }
    name[sizeof name - 1] = '\0';
    puts(name);
    return 0;
}


/*
 * sync - Flush filesystem buffers
 *
 * Usage: sync
 */

#include <stdio.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc != 1) {
        fprintf(stderr, "Usage: sync\n");
        return 1;
    }

    sync();

    return 0;
}


/*
 * stat - Display file information
 *
 * Usage: stat file ...
 */

#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

static const char *file_type(mode_t mode)
{
    if (S_ISREG(mode))  return "regular file";
    if (S_ISDIR(mode))  return "directory";
    if (S_ISCHR(mode))  return "character device";
    if (S_ISBLK(mode))  return "block device";
    if (S_ISFIFO(mode)) return "FIFO";
    if (S_ISLNK(mode))  return "symbolic link";
    if (S_ISSOCK(mode)) return "socket";

    return "unknown";
}

static void show_time(const char *name, time_t t)
{
    char buffer[64];
    struct tm *tm = localtime(&t);

    if (tm && strftime(buffer, sizeof(buffer),
                       "%Y-%m-%d %H:%M:%S", tm))
        printf("  %-12s %s\n", name, buffer);
}

static void show_stat(const char *path)
{
    struct stat st;

    if (stat(path, &st) != 0) {
        perror(path);
        return;
    }

    printf("  File: %s\n", path);
    printf("  Type: %s\n", file_type(st.st_mode));
    printf("  Size: %lld bytes\n", (long long)st.st_size);
    printf("Blocks: %lld\n", (long long)st.st_blocks);
    printf("  IO Block: %ld bytes\n", (long)st.st_blksize);
    printf("  Device: %u\n", (unsigned int)st.st_dev);
    printf("  Inode: %llu\n", (unsigned long long)st.st_ino);
    printf("  Links: %lu\n", (unsigned long)st.st_nlink);
    printf("  Access: %04o\n", (unsigned int)(st.st_mode & 07777));
    printf("  UID: %u\n", (unsigned int)st.st_uid);
    printf("  GID: %u\n", (unsigned int)st.st_gid);

    show_time("Access:", st.st_atime);
    show_time("Modify:", st.st_mtime);
    show_time("Change:", st.st_ctime);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "Usage: stat file ...\n");
        return 1;
    }

    int errors = 0;

    for (int i = 1; i < argc; i++) {
        show_stat(argv[i]);

        if (i + 1 < argc)
            printf("\n");
    }

    return errors;
}

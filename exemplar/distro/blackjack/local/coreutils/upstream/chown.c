#define _POSIX_C_SOURCE 200809L
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int number(const char *s, unsigned long *value)
{
    char *end;
    if (*s < '0' || *s > '9') return 0;
    errno = 0;
    *value = strtoul(s, &end, 10);
    return !errno && !*end;
}
int main(int argc, char **argv)
{
    char spec[256], *group;
    uid_t uid = (uid_t)-1;
    gid_t gid = (gid_t)-1;
    unsigned long n;
    int i, failed = 0;
    if (argc < 3 || strlen(argv[1]) >= sizeof spec) {
        fprintf(stderr, "usage: chown OWNER[:GROUP] FILE...\n");
        return 1;
    }
    strcpy(spec, argv[1]);
    group = strchr(spec, ':');
    if (group) *group++ = '\0';
    if (*spec) {
        struct passwd *pw = getpwnam(spec);
        if (pw) uid = pw->pw_uid;
        else if (number(spec, &n) && (unsigned long)(uid_t)n == n &&
                 (uid_t)n != (uid_t)-1) uid = (uid_t)n;
        else { fprintf(stderr, "chown: invalid owner: %s\n", spec); return 1; }
        if (group && !*group) {
            if (!pw) pw = getpwuid(uid);
            if (!pw) { fprintf(stderr, "chown: unknown primary group\n"); return 1; }
            gid = pw->pw_gid;
        }
    }
    if (group && *group) {
        struct group *gr = getgrnam(group);
        if (gr) gid = gr->gr_gid;
        else if (number(group, &n) && (unsigned long)(gid_t)n == n &&
                 (gid_t)n != (gid_t)-1) gid = (gid_t)n;
        else { fprintf(stderr, "chown: invalid group: %s\n", group); return 1; }
    }
    if (uid == (uid_t)-1 && gid == (gid_t)-1) {
        fprintf(stderr, "chown: missing owner or group\n");
        return 1;
    }
    for (i = 2; i < argc; ++i)
        if (chown(argv[i], uid, gid) < 0) {
            perror(argv[i]);
            failed = 1;
        }
    return failed;
}

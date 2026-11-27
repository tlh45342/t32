```c
/*
 * uname.c - Generic system identification utility
 *
 * Usage:
 *   uname        Print system name
 *   uname -a     Print all available information
 *   uname -s     System name
 *   uname -n     Node name
 *   uname -r     Release
 *   uname -v     Version
 *   uname -m     Machine architecture
 *   uname -o     Operating system
 *
 * Build:
 *   Linux:   cc -std=c11 -Wall -Wextra -o uname uname.c
 *   Windows: cl /W4 uname.c
 */

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/utsname.h>
#endif

struct system_info {
    char sysname[128];
    char nodename[128];
    char release[128];
    char version[256];
    char machine[128];
    char os[128];
};

static void copy_string(char *dst, size_t size, const char *src)
{
    if (size == 0)
        return;

    if (src == NULL)
        src = "unknown";

    snprintf(dst, size, "%s", src);
}

static void get_system_info(struct system_info *info)
{
    memset(info, 0, sizeof(*info));

#ifdef _WIN32
    {
        SYSTEM_INFO si;
        DWORD size = (DWORD)sizeof(info->nodename);

        copy_string(info->sysname, sizeof(info->sysname),
                    "Windows");

        if (!GetComputerNameA(info->nodename, &size))
            copy_string(info->nodename,
                        sizeof(info->nodename), "unknown");

        GetNativeSystemInfo(&si);

        switch (si.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64:
            copy_string(info->machine, sizeof(info->machine),
                        "x86_64");
            break;

        case PROCESSOR_ARCHITECTURE_INTEL:
            copy_string(info->machine, sizeof(info->machine),
                        "i386");
            break;

        case PROCESSOR_ARCHITECTURE_ARM64:
            copy_string(info->machine, sizeof(info->machine),
                        "aarch64");
            break;

        case PROCESSOR_ARCHITECTURE_ARM:
            copy_string(info->machine, sizeof(info->machine),
                        "arm");
            break;

        default:
            copy_string(info->machine, sizeof(info->machine),
                        "unknown");
            break;
        }

        /*
         * Generic Win32 APIs do not provide a simple,
         * reliable cross-version kernel release string.
         */
        copy_string(info->release, sizeof(info->release),
                    "unknown");
        copy_string(info->version, sizeof(info->version),
                    "Win32");
        copy_string(info->os, sizeof(info->os), "Windows");
    }
#else
    {
        struct utsname u;

        if (uname(&u) == 0) {
            copy_string(info->sysname, sizeof(info->sysname),
                        u.sysname);
            copy_string(info->nodename, sizeof(info->nodename),
                        u.nodename);
            copy_string(info->release, sizeof(info->release),
                        u.release);
            copy_string(info->version, sizeof(info->version),
                        u.version);
            copy_string(info->machine, sizeof(info->machine),
                        u.machine);
            copy_string(info->os, sizeof(info->os), u.sysname);
        } else {
            copy_string(info->sysname, sizeof(info->sysname),
                        "unknown");
            copy_string(info->nodename, sizeof(info->nodename),
                        "unknown");
            copy_string(info->release, sizeof(info->release),
                        "unknown");
            copy_string(info->version, sizeof(info->version),
                        "unknown");
            copy_string(info->machine, sizeof(info->machine),
                        "unknown");
            copy_string(info->os, sizeof(info->os), "unknown");
        }
    }
#endif
}

static void print_field(const char *value, int *printed)
{
    if (*printed)
        putchar(' ');

    fputs(value, stdout);
    *printed = 1;
}

int main(int argc, char **argv)
{
    struct system_info info;
    int s = 0, n = 0, r = 0, v = 0, m = 0, o = 0;
    int all = 0;
    int i, printed = 0;

    get_system_info(&info);

    for (i = 1; i < argc; i++) {
        const char *p;

        if (strcmp(argv[i], "--help") == 0) {
            puts("Usage: uname [OPTION]...");
            puts("  -s  system name");
            puts("  -n  node name");
            puts("  -r  release");
            puts("  -v  version");
            puts("  -m  machine");
            puts("  -o  operating system");
            puts("  -a  all available information");
            return 0;
        }

        if (strcmp(argv[i], "--") == 0)
            break;

        if (argv[i][0] != '-' || argv[i][1] == '\0') {
            fprintf(stderr, "uname: unexpected argument: %s\n",
                    argv[i]);
            return 1;
        }

        for (p = argv[i] + 1; *p; p++) {
            switch (*p) {
            case 's': s = 1; break;
            case 'n': n = 1; break;
            case 'r': r = 1; break;
            case 'v': v = 1; break;
            case 'm': m = 1; break;
            case 'o': o = 1; break;
            case 'a': all = 1; break;

            default:
                fprintf(stderr,
                        "uname: invalid option -- '%c'\n", *p);
                return 1;
            }
        }
    }

    if (all || !(s || n || r || v || m || o)) {
        s = n = r = v = m = 1;
        /* -a includes -o where available. */
        o = all;
    }

    if (s) print_field(info.sysname, &printed);
    if (n) print_field(info.nodename, &printed);
    if (r) print_field(info.release, &printed);
    if (v) print_field(info.version, &printed);
    if (m) print_field(info.machine, &printed);
    if (o) print_field(info.os, &printed);

    putchar('\n');
    return 0;
}
```

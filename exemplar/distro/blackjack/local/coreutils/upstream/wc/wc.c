/*
 * wc - count lines, words, and bytes
 * Build: cc -std=c99 -Wall -Wextra -O2 wc.c -o wc
 * Usage: wc [-l] [-w] [-c] [--] [file ...]
 */

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

struct counts {
    unsigned long long lines, words, bytes;
};

static int count_stream(FILE *fp, struct counts *out)
{
    int ch, in_word = 0;

    memset(out, 0, sizeof(*out));
    while ((ch = fgetc(fp)) != EOF) {
        out->bytes++;

        if (ch == '\n')
            out->lines++;

        if (isspace((unsigned char)ch))
            in_word = 0;
        else if (!in_word) {
            out->words++;
            in_word = 1;
        }
    }

    return ferror(fp) ? -1 : 0;
}

static void add_counts(struct counts *total, const struct counts *one)
{
    total->lines += one->lines;
    total->words += one->words;
    total->bytes += one->bytes;
}

static void print_counts(const struct counts *c,
                         int lines, int words, int bytes, const char *name)
{
    int first = 1;

    if (lines) {
        printf("%7llu", c->lines);
        first = 0;
    }

    if (words) {
        if (!first) putchar(' ');
        printf("%7llu", c->words);
        first = 0;
    }

    if (bytes) {
        if (!first) putchar(' ');
        printf("%7llu", c->bytes);
        first = 0;
    }

    if (name != NULL) {
        if (!first) putchar(' ');
        printf(" %s", name);
    }

    putchar('\n');
}

static void usage(const char *program)
{
    fprintf(stderr,
        "Usage: %s [-l] [-w] [-c] [--] [file ...]\n"
        "  -l  print newline counts\n"
        "  -w  print word counts\n"
        "  -c  print byte counts\n"
        "With no options, print all three counts.\n"
        "With no files, read standard input. Use '-' for standard input.\n",
        program);
}

int main(int argc, char **argv)
{
    int lines = 0, words = 0, bytes = 0;
    int options_done = 0, first_file = argc, file_count = 0, errors = 0;
    int i;
    struct counts total = { 0, 0, 0 };

    for (i = 1; i < argc; ++i) {
        const char *p;
        const char *arg = argv[i];

        if (!options_done && strcmp(arg, "--") == 0) {
            options_done = 1;
            continue;
        }

        if (!options_done && arg[0] == '-' && arg[1] != '\0'
            && strcmp(arg, "-") != 0) {
            for (p = arg + 1; *p; ++p) {
                if (*p == 'l')
                    lines = 1;
                else if (*p == 'w')
                    words = 1;
                else if (*p == 'c')
                    bytes = 1;
                else {
                    fprintf(stderr, "%s: invalid option -- '%c'\n",
                            argv[0], *p);
                    usage(argv[0]);
                    return 1;
                }
            }
        } else {
            first_file = i;
            break;
        }
    }

    if (!lines && !words && !bytes)
        lines = words = bytes = 1;

    if (first_file == argc) {
        struct counts c;

        if (count_stream(stdin, &c) != 0) {
            fprintf(stderr, "%s: standard input: read error\n", argv[0]);
            return 1;
        }

        print_counts(&c, lines, words, bytes, NULL);
        return 0;
    }

    for (i = first_file; i < argc; ++i) {
        const char *name = argv[i];
        FILE *fp;
        int close_file;
        struct counts c;

        if (strcmp(name, "-") == 0) {
            fp = stdin;
            close_file = 0;
        } else {
            fp = fopen(name, "rb");
            close_file = 1;

            if (fp == NULL) {
                fprintf(stderr, "%s: %s: %s\n",
                        argv[0], name, strerror(errno));
                errors = 1;
                continue;
            }
        }

        if (count_stream(fp, &c) != 0) {
            fprintf(stderr, "%s: %s: read error\n", argv[0], name);
            errors = 1;
        } else {
            print_counts(&c, lines, words, bytes, name);
            add_counts(&total, &c);
            ++file_count;
        }

        if (close_file && fclose(fp) != 0) {
            fprintf(stderr, "%s: %s: close error\n", argv[0], name);
            errors = 1;
        }
    }

    if (file_count > 1)
        print_counts(&total, lines, words, bytes, "total");

    return errors ? 1 : 0;
}

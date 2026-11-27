int write(int fd, char *buf, int count);
int bj_sleep_ms(int ms);
int bj_args(void);

int slen(char *s) {
    int n;
    n = 0;
    while (s[n]) n = n + 1;
    return n;
}

int puts1(char *s) {
    return write(1, s, slen(s));
}

int main(void) {
    char *p;
    int seconds;
    int digit;
    int rc;
    p = bj_args();
    seconds = 0;
    if (*p == 0) {
        puts1("usage: sleep SECONDS\r\n");
        return 1;
    }
    while (*p) {
        if (*p < 48 || *p > 57) {
            puts1("sleep: invalid seconds\r\n");
            return 1;
        }
        digit = *p - 48;
        seconds = seconds * 10 + digit;
        p = p + 1;
    }
    if (seconds > 60) {
        puts1("sleep: maximum 60 seconds\r\n");
        return 1;
    }
    rc = bj_sleep_ms(seconds * 1000);
    return rc;
}

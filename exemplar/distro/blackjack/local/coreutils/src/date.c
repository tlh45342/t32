/* T32 date: unsigned 32-bit RTC epoch, UTC 1970..2106.
 * Adapted from O:/local/coreutil/date.c; no hosted time.h yet.
 */
extern int blackjack_write(int fd, char *buffer, int length);
int putchar(int c)
{
    char b[2];
    b[0] = c;
    blackjack_write(1, b, 1);
    return c;
}
extern int rtc_split(int *days, int *seconds);
int two(int n)
{
    putchar(48 + n / 10);
    putchar(48 + n % 10);
    return 0;
}
int four(int n)
{
    putchar(48 + (n / 1000) % 10);
    putchar(48 + (n / 100) % 10);
    two(n % 100);
    return 0;
}
int main(void)
{
    int days;
    int seconds;
    int z;
    int era;
    int doe;
    int yoe;
    int y;
    int doy;
    int mp;
    int d;
    int m;
    rtc_split(&days, &seconds);
    z = days + 719468;
    era = z / 146097;
    doe = z - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp + 3;
    if (mp >= 10) {
        m = mp - 9;
    }
    if (m <= 2) {
        y = y + 1;
    }
    four(y);
    putchar(45);
    two(m);
    putchar(45);
    two(d);
    putchar(32);
    two(seconds / 3600);
    putchar(58);
    two((seconds / 60) % 60);
    putchar(58);
    two(seconds % 60);
    putchar(32);
    putchar(85);
    putchar(84);
    putchar(67);
    putchar(10);
    return 0;
}

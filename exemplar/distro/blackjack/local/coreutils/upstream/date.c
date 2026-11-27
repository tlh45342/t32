#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t now;
    struct tm *tm;

    now = time((time_t *)0);
    tm = localtime(&now);
    if (!tm)
        return 1;

    printf("%04d-%02d-%02d %02d:%02d:%02d\n",
           tm->tm_year + 1900,
           tm->tm_mon + 1,
           tm->tm_mday,
           tm->tm_hour,
           tm->tm_min,
           tm->tm_sec);
    return 0;
}

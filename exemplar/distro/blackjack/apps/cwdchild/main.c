extern int blackjack_open(char *path, int flags);
extern int blackjack_close(int fd);
extern int blackjack_write(int fd, char *buffer, int length);
int main(void)
{
    int fd;
    fd = blackjack_open("os-release", 0);
    if (fd < 0) { blackjack_write(1, "cwdchild: relative open FAIL\n", 29); return 1; }
    blackjack_close(fd);
    blackjack_write(1, "cwdchild: relative open PASS\n", 29);
    return 0;
}

extern int blackjack_write(int fd, char *buffer, int length);

int main(void)
{
    char *message;
    int result;
    message = "Hello from /usr/local/bin/hello\n";
    result = blackjack_write(1, message, 32);
    if (result != 32) return 1;
    return 0;
}

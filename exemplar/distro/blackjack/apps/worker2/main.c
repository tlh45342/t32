/* Scheduler worker 2: ordinary C entry via shared BLACKJACK crt0. */
extern int blackjack_write(int fd, char *text, int length);
extern int blackjack_yield(void);
int main(void)
{
    blackjack_write(1, "worker2: 1\n", 11);
    blackjack_yield();
    blackjack_write(1, "worker2: 2\n", 11);
    blackjack_yield();
    blackjack_write(1, "worker2: 3\n", 11);
    return 0;
}

/* BLACKJACK process listing: kernel UID metadata supplies ownership. */
extern int blackjack_getargs(char *buffer, int length);
extern int blackjack_ps(void);
extern int blackjack_ps_aux(void);
extern int blackjack_write(int fd, char *buffer, int length);

int main(void)
{
    char args[96];
    int i;
    int seen;
    int c;
    if (blackjack_getargs(args, 96) < 0)
        return 1;
    i = 0;
    while (args[i] != 0) {
        if (args[i] == 32) break;
        i = i + 1;
    }
    seen = 0;
    while (args[i] != 0) {
        while (args[i] == 32)
            i = i + 1;
        if (args[i] == 0)
            break;
        if (args[i] == 45)
            i = i + 1;
        if (args[i] == 0) return 2;
        if (args[i] == 32) return 2;
        while (args[i] != 0) {
            if (args[i] == 32) break;
            c = args[i];
            if (c != 97) {
                if (c != 117) {
                    if (c != 120) return 2;
                }
            }
            seen = 1;
            i = i + 1;
        }
    }
    if (seen != 0)
        return blackjack_ps_aux();
    return blackjack_ps();
}

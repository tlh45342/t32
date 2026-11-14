/* Verify nested C frames and return-value preservation on the guest stack. */
extern int blackjack_write(int fd, char *message, int length);
int stackprobe_depth(int depth)
{
    int local;
    local = depth + 7;
    if (depth == 0) return local;
    return stackprobe_depth(depth - 1) + 1;
}
int main(void)
{
    if (stackprobe_depth(32) != 39) return 1;
    blackjack_write(1, "stackprobe: PASS\n", 17);
    return 0;
}

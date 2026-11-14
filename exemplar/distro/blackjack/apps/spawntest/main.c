extern int blackjack_write(int fd, char *buffer, int length);
extern int blackjack_spawn(char *path);
extern int blackjack_wait(int pid, int *status);
extern int blackjack_chdir(char *path);

int main(void)
{
    int pid;
    int got;
    int status;

    pid = blackjack_spawn("/bin/true");
    if (pid < 2) { blackjack_write(1, "waittest: true spawn failed\n", 28); return 1; }
    status = -99;
    got = blackjack_wait(pid, &status);
    if (got != pid) { blackjack_write(1, "waittest: true wait failed\n", 27); return 1; }
    if (status != 0) { blackjack_write(1, "waittest: true status failed\n", 29); return 1; }
    blackjack_write(1, "waittest: true status 0 PASS\n", 29);

    pid = blackjack_spawn("/bin/false");
    if (pid < 2) { blackjack_write(1, "waittest: false spawn failed\n", 29); return 1; }
    status = -99;
    got = blackjack_wait(pid, &status);
    if (got != pid) { blackjack_write(1, "waittest: false wait failed\n", 28); return 1; }
    if (status != 1) { blackjack_write(1, "waittest: false status failed\n", 30); return 1; }
    blackjack_write(1, "waittest: false status 1 PASS\n", 30);
    blackjack_write(1, "waittest: PASS\n", 15);
    if (blackjack_chdir("/etc") != 0) { blackjack_write(1, "cwdtest: chdir failed\n", 22); return 1; }
    pid = blackjack_spawn("/usr/local/bin/cwdchild");
    if (pid < 2) { blackjack_write(1, "cwdtest: spawn failed\n", 22); return 1; }
    status = -99;
    got = blackjack_wait(pid, &status);
    if (got != pid) { blackjack_write(1, "cwdtest: child wait failed\n", 27); return 1; }
    if (status != 0) { blackjack_write(1, "cwdtest: child status failed\n", 29); return 1; }
    blackjack_write(1, "cwdtest: inherited /etc PASS\n", 29);
    return 0;
}

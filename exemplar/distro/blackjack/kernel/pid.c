/* PID 1 reserved; PIDs 2..32768. PCB base 0x2400, 8 slots x 160. */
int pid_word(int address)
{
    int *p;
    p = address;
    return *p;
}
int pid_put_word(int address, int value)
{
    int *p;
    p = address;
    *p = value;
    return 0;
}
int pid_in_use(int pid)
{
    int slot;
    int pcb;
    for (slot = 0; slot < 8; slot = slot + 1) {
        pcb = 0x2400 + slot * 160;
        if (pid_word(pcb + 8) != 0) {
            if (pid_word(pcb) == pid)
                return 1;
        }
    }
    return 0;
}
int pid_allocate(void)
{
    int candidate = pid_word(0x2900);
    int tries;
    int next;
    if (candidate < 2)
        candidate = 2;
    if (candidate > 32768)
        candidate = 2;
    for (tries = 0; tries < 32767; tries = tries + 1) {
        if (pid_in_use(candidate) == 0) {
            next = candidate + 1;
            if (next > 32768)
                next = 2;
            pid_put_word(0x2900, next);
            return candidate;
        }
        candidate = candidate + 1;
        if (candidate > 32768)
            candidate = 2;
    }
    return 0;
}

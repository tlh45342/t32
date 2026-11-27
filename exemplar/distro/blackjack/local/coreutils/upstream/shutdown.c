int write(int fd, const char *s, int count);
int bj_shutdown(void);

int main(void) {
    int rc;
    rc = write(1, "System halted.\r\n", 16);
    rc = bj_shutdown();
    return rc;
}

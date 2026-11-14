#include "t32.h"
#include <stdio.h>
#include <stdint.h>

int main(int argc, char **argv)
{
    static const uint8_t mac1[6] = {0x02,0x53,0x59,0x00,0x02,0x01};
    static const uint8_t mac2[6] = {0x02,0x53,0x59,0x00,0x02,0x02};
    const char *host = argc > 1 ? argv[1] : "127.0.0.1";
    t32_machine_t *vm1 = t32_create(T32_DEFAULT_MEMORY_SIZE);
    t32_machine_t *vm2 = t32_create(T32_DEFAULT_MEMORY_SIZE);
    int rc = 1;

    if (!vm1 || !vm2) {
        puts("FAIL create two machines");
        goto out;
    }
    if (!t32_net_attach(vm1, host, 9999, "Blackjack-T32", mac1)) {
        puts("FAIL VM1 attach");
        goto out;
    }
    puts("PASS VM1 endpoint Blackjack-T32 attached");

    if (!t32_net_attach(vm2, host, 9999, "Blackjack vm2 [T32]", mac2)) {
        puts("FAIL VM2 attach");
        goto out;
    }
    puts("PASS VM2 endpoint Blackjack vm2 [T32] attached");

    if (!t32_net_is_attached(vm1) || !t32_net_is_attached(vm2)) {
        puts("FAIL both endpoints did not remain attached");
        goto out;
    }
    puts("PASS both T32 endpoints coexist");
    rc = 0;

out:
    if (vm2) t32_destroy(vm2);
    if (vm1) t32_destroy(vm1);
    return rc;
}

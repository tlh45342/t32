#include "t32.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static int wr32(t32_machine_t *m, uint32_t a, uint32_t v) {
    uint8_t b[4]={(uint8_t)v,(uint8_t)(v>>8),(uint8_t)(v>>16),(uint8_t)(v>>24)};
    return t32_write_memory(m,a,b,4)?0:-1;
}
int main(int argc,char **argv) {
    static const uint8_t mac[6]={0x02,0x53,0x59,0x00,0x02,0x01};
    static const uint8_t dst[6]={0x02,0x53,0x59,0x00,0x01,0x01};
    static const char msg[]="HELLO FROM T32 NIC";
    uint8_t f[60]={0}; t32_machine_t *m; size_t n=14+sizeof(msg)-1;
    const char *host=argc>1?argv[1]:"127.0.0.1";
    memcpy(f,dst,6);memcpy(f+6,mac,6);f[12]=0x88;f[13]=0xb5;memcpy(f+14,msg,sizeof(msg)-1);
    m=t32_create(T32_DEFAULT_MEMORY_SIZE); if(!m){puts("FAIL create");return 1;}
    if(!t32_net_attach(m,host,9999,"t32-nic-test",mac)){puts("FAIL attach");t32_destroy(m);return 1;}
    if(!t32_write_memory(m,T32_NET_BASE+T32_NET_TX_DATA_OFFSET,f,sizeof(f)) || wr32(m,T32_NET_BASE+T32_NET_REG_TX_LEN,(uint32_t)sizeof(f))<0 || wr32(m,T32_NET_BASE+T32_NET_REG_COMMAND,T32_NET_COMMAND_SEND)<0){puts("FAIL MMIO send");t32_destroy(m);return 1;}
    printf("T32 NIC TX %u bytes\n",(unsigned)sizeof(f)); printf("payload: %s\n",msg); puts("PASS"); t32_destroy(m); (void)n; return 0;
}

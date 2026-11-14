#include "ntp_wire.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    uint8_t req[48]={0},reply[48];
    int n,i;
    req[0]=0x23; /* NTPv4 client */
    req[2]=6;
    for(i=0;i<8;i++)req[40+i]=(uint8_t)(i+1);
    n=ntp_build_server_reply(req,48,reply,48,1700000000u,0,0,0);
    assert(n==48 && reply[0]==0xe4 && reply[1]==16);
    assert(reply[12]=='I' && reply[13]=='N');
    assert(memcmp(reply+24,req+40,8)==0);
    assert(reply[40]==0xe8); /* epoch seconds high byte for chosen time */
    n=ntp_build_server_reply(req,48,reply,48,1700000000u,0,1,2);
    assert(n==48 && reply[0]==0x24 && reply[1]==2);
    assert(memcmp(reply+24,req+40,8)==0);
    req[0]=0x24;assert(ntp_build_server_reply(req,48,reply,48,0,0,0,0)==-1);
    req[0]=0x23;assert(ntp_build_server_reply(req,47,reply,48,0,0,0,0)==-1);
    puts("PASS ntp wire: v4 client, originate, unsynced/synced, invalid packets");
    return 0;
}

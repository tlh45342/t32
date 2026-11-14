#include "ntp_wire.h"
#include <string.h>

static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)(v>>24);
    p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8);
    p[3]=(uint8_t)v;
}
static void timestamp(uint8_t *p, uint32_t seconds, uint32_t fraction) {
    put32(p,seconds);
    put32(p+4,fraction);
}
int ntp_build_server_reply(const uint8_t *request, size_t request_len,
                          uint8_t *reply, size_t reply_capacity,
                          uint32_t unix_seconds, uint32_t fraction,
                          int synchronized, uint8_t stratum) {
    unsigned version;
    uint32_t seconds;
    if(!request || !reply || request_len<NTP_PACKET_SIZE ||
       reply_capacity<NTP_PACKET_SIZE) return -1;
    if((request[0]&7)!=3) return -1; /* only client mode */
    version=(request[0]>>3)&7;
    if(version!=3 && version!=4) return -1;
    memset(reply,0,NTP_PACKET_SIZE);
    reply[0]=(uint8_t)(0xc0|(version<<3)|4);
    if(synchronized && stratum>=1 && stratum<=15) {
        reply[0]=(uint8_t)((version<<3)|4); /* LI=0 */
        reply[1]=stratum;
        reply[12]='T';reply[13]='3';reply[14]='2';reply[15]=' ';
    } else {
        reply[1]=16;
        reply[12]='I';reply[13]='N';reply[14]='I';reply[15]='T';
    }
    reply[2]=request[2]; /* poll exponent */
    reply[3]=0; /* conservative 1-second precision until subsecond clock exists */
    memcpy(reply+24,request+40,8); /* originate = client transmit */
    seconds=unix_seconds+NTP_UNIX_DELTA;
    timestamp(reply+16,seconds,fraction); /* reference */
    timestamp(reply+32,seconds,fraction); /* receive */
    timestamp(reply+40,seconds,fraction); /* transmit */
    return NTP_PACKET_SIZE;
}

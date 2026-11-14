#ifndef BLACKJACK_NTP_WIRE_H
#define BLACKJACK_NTP_WIRE_H
#include <stddef.h>
#include <stdint.h>
#define NTP_PORT 123
#define NTP_PACKET_SIZE 48
#define NTP_UNIX_DELTA 2208988800UL
/* Returns 48 for a valid client request, -1 for an invalid request.
 * A server without synchronized time MUST NOT advertise itself as synced.
 * When synchronized=0, reply has LI=3, stratum=16, refid="INIT".
 * All timestamps are NTP 64-bit seconds/fraction, network byte order.
 */
int ntp_build_server_reply(const uint8_t *request, size_t request_len,
                          uint8_t *reply, size_t reply_capacity,
                          uint32_t unix_seconds, uint32_t fraction,
                          int synchronized, uint8_t stratum);
#endif

#ifndef BLACKJACK_NTP_SERVER_H
#define BLACKJACK_NTP_SERVER_H
#include <stdint.h>
#include <stddef.h>
/* Portable NTP packet server. The OS-specific UDP implementation is separate. */
int ntp_serve_once(int fd, uint32_t unix_seconds, uint32_t fraction,
                   int synchronized, uint8_t stratum);
int ntp_open_server(const char *address, uint16_t port);
#endif

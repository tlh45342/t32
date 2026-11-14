#define _POSIX_C_SOURCE 200809L
#include "ntp_server.h"
#include "ntp_wire.h"
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/* POSIX adapter. On Blackjack/T32 this layer will use guest UDP syscalls. */
int ntp_open_server(const char *address, uint16_t port)
{
    int fd;
    int reuse = 1;
    struct sockaddr_in local;
    fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd < 0) return -1;
    (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_port = htons(port);
    if (inet_pton(AF_INET, address, &local.sin_addr) != 1) {
        close(fd);
        errno = EINVAL;
        return -1;
    }
    if (bind(fd, (const struct sockaddr *)&local, sizeof(local)) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}
int ntp_serve_once(int fd, uint32_t unix_seconds, uint32_t fraction,
                   int synchronized, uint8_t stratum)
{
    uint8_t request[512];
    uint8_t reply[NTP_PACKET_SIZE];
    struct sockaddr_in remote;
    socklen_t remote_len = sizeof(remote);
    ssize_t received;
    int length;
    received = recvfrom(fd, request, sizeof(request), 0,
                        (struct sockaddr *)&remote, &remote_len);
    if (received < 0) return -1;
    length = ntp_build_server_reply(request, (size_t)received,
                                    reply, sizeof(reply), unix_seconds,
                                    fraction, synchronized, stratum);
    if (length < 0) return 0; /* invalid packet: drop */
    if (sendto(fd, reply, (size_t)length, 0,
               (const struct sockaddr *)&remote, remote_len) != length)
        return -1;
    return 1;
}

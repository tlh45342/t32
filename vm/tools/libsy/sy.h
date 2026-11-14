#ifndef LIBSY_SY_H
#define LIBSY_SY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SY_DEFAULT_PORT 9999
#define SY_MAC_LEN 6
#define SY_MAX_FRAME 65535u

typedef struct sy_client sy_client_t;

typedef struct sy_endpoint {
    uint32_t endpoint_id;
    char name[64];
    uint8_t mac[SY_MAC_LEN];
} sy_endpoint_t;

sy_client_t *sy_open(const char *host, uint16_t port, const char *client_name);
void sy_close(sy_client_t *client);
const char *sy_error(const sy_client_t *client);

int sy_endpoint_create(sy_client_t *client, const char *name,
                       const uint8_t mac[SY_MAC_LEN], sy_endpoint_t *out);
int sy_endpoint_lookup(sy_client_t *client, const char *name, sy_endpoint_t *out);
int sy_subscribe(sy_client_t *client, uint32_t endpoint_id, int promisc);
int sy_send(sy_client_t *client, uint32_t endpoint_id,
            const void *frame, size_t frame_len);
/* timeout_ms: <0 wait forever, 0 poll, >0 bounded wait. */
int sy_recv(sy_client_t *client, uint32_t *endpoint_id,
            void *frame, size_t capacity, size_t *frame_len, int timeout_ms);

int sy_mac_parse(const char *text, uint8_t mac[SY_MAC_LEN]);
void sy_mac_format(const uint8_t mac[SY_MAC_LEN], char out[18]);

#ifdef __cplusplus
}
#endif
#endif

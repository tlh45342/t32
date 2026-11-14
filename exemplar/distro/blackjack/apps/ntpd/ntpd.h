#ifndef BLACKJACK_NTPD_H
#define BLACKJACK_NTPD_H
#define NTP_SERVER_MAX 95
#define NTP_DEFAULT_POLL 64
typedef struct {
    char server[96];
    int poll_interval;
    int configured;
} ntp_config_t;
int ntp_config_load(ntp_config_t *config, char *path);
int ntp_network_init(void);
int ntp_daemonize(void);
#endif

int main(int argc, char **argv)
{
    ntp_config_t config;

    ntp_config_load(&config, "/etc/ntp.conf");

    ntp_daemonize();

    ntp_network_init();

    while (1)
    {
        ntp_peer_t *peer = ntp_select_peer();

        ntp_packet_t request;
        ntp_packet_t response;

        ntp_build_request(&request);

        ntp_send(peer, &request);

        if (ntp_receive(peer, &response))
        {
            ntp_sample_t sample;

            ntp_calculate(&request, &response, &sample);

            ntp_adjust_clock(&sample);
        }

        sleep(config.poll_interval);
    }

    return 0;
}
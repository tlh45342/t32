# ntpd: portability and UDP integration

The `ntp_wire.c` protocol core uses standard C11 headers:
`<stdint.h>`, `<stddef.h>`, and `<string.h>`.
It compiles with GCC on Windows and Linux.

The `ntp_server_posix.c` transport adapter uses Linux/POSIX APIs:
`<arpa/inet.h>`, `<netinet/in.h>`, `<sys/socket.h>`,
`<sys/types.h>`, `<unistd.h>`, `<errno.h>`.
Compile and test on Debian/Ubuntu:

    gcc -std=c11 -Wall -Wextra -Werror ntp_wire.c test_ntp_wire.c -o test_ntp_wire
    ./test_ntp_wire
    gcc -std=c11 -Wall -Wextra -Werror ntp_wire.c ntp_server_posix.c test_ntp_udp.c -o test_ntp_udp
    ./test_ntp_udp

The UDP test binds **127.0.0.1 on an ephemeral port**, so it does not
require root or expose a service to the network. The test forks a child
to process one packet and verifies the 48-byte response.

The current Blackjack/T32 kernel has Ethernet/ARP/IPv4/ICMP but no
UDP socket API. Therefore the POSIX adapter is NOT yet linked into
the Blackjack guest executable; `ntpd --check` is still Stage 1.
The next kernel sprint needs socket/bind/sendto/recvfrom/close
(or a deliberately smaller UDP API), UDP checksum validation,
demultiplexing by destination port, and a packet receive queue.
Add guest integration and two-VM regression before claiming NTP server PASS.

Time precision is currently advertised as 1 second and the server
reports LI=3, stratum 16 unless an upstream clock is synchronized.
Never advertise a synchronized time source solely from the host RTC.

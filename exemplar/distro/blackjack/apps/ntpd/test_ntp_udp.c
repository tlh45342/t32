#define _POSIX_C_SOURCE 200809L
#include "ntp_server.h"
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
int main(void)
{
    int fd, client, status;
    struct sockaddr_in addr;
    socklen_t alen;
    uint8_t req[48]={0}, reply[48];
    pid_t pid;
    ssize_t n;
    fd=ntp_open_server("127.0.0.1",0);
    assert(fd>=0);
    alen=sizeof(addr);
    assert(getsockname(fd,(struct sockaddr *)&addr,&alen)==0);
    pid=fork();
    assert(pid>=0);
    if(pid==0) {
        int result=ntp_serve_once(fd,1700000000u,0,0,0);
        close(fd);
        _exit(result==1?0:1);
    }
    client=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    assert(client>=0);
    req[0]=0x23;req[2]=6;req[40]=0x11;req[47]=0x88;
    assert(sendto(client,req,sizeof(req),0,(struct sockaddr *)&addr,sizeof(addr))==48);
    n=recvfrom(client,reply,sizeof(reply),0,NULL,NULL);
    assert(n==48);
    assert(reply[0]==0xe4 && reply[1]==16);
    assert(reply[24]==0x11 && reply[31]==0x88);
    close(client);close(fd);
    assert(waitpid(pid,&status,0)==pid);
    assert(WIFEXITED(status) && WEXITSTATUS(status)==0);
    puts("PASS NTP UDP loopback: request -> server -> unsynchronized reply");
    return 0;
}

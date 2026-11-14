#ifndef _WIN32
#define _POSIX_C_SOURCE 200112L
#endif
#include "sy.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sy_socket_t;
#define SY_BAD_SOCKET INVALID_SOCKET
#define sy_sock_close closesocket
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int sy_socket_t;
#define SY_BAD_SOCKET (-1)
#define sy_sock_close close
#endif

#define SY_VERSION 1u
#define SY_HELLO 1u
#define SY_WELCOME 2u
#define SY_ENDPOINT_CREATE 10u
#define SY_ENDPOINT_CREATED 11u
#define SY_ENDPOINT_LOOKUP 12u
#define SY_ENDPOINT_INFO 13u
#define SY_SUBSCRIBE 20u
#define SY_SUBSCRIBED 21u
#define SY_PACKET_OUT 30u
#define SY_PACKET_IN 31u
#define SY_ERROR 100u
#define SY_FLAG_PROMISC 1u
#define SY_MAX_MESSAGE (1024u * 1024u)

struct sy_client { sy_socket_t fd; char error[256]; };

static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }
static void put32(uint8_t *p, uint32_t v) { p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16); p[2]=(uint8_t)(v>>8); p[3]=(uint8_t)v; }
static uint16_t get16(const uint8_t *p) { return (uint16_t)(((uint16_t)p[0]<<8)|p[1]); }
static uint32_t get32(const uint8_t *p) { return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3]; }
static void seterr(sy_client_t *c, const char *s) { if(c) snprintf(c->error,sizeof(c->error),"%s",s?s:"error"); }

#ifdef _WIN32
static int sockets_init(void) { WSADATA w; return WSAStartup(MAKEWORD(2,2),&w)==0 ? 0 : -1; }
#else
static int sockets_init(void) { return 0; }
#endif

static int send_all(sy_socket_t fd,const uint8_t *p,size_t n){ while(n){ int k=send(fd,(const char*)p,(int)n,0); if(k<=0)return -1; p+=k;n-=(size_t)k;}return 0; }
static int recv_all(sy_socket_t fd,uint8_t *p,size_t n){ while(n){ int k=recv(fd,(char*)p,(int)n,0); if(k<=0)return -1; p+=k;n-=(size_t)k;}return 0; }

static int send_msg(sy_client_t *c,uint16_t type,uint32_t ep,uint32_t flags,const void *payload,size_t plen){
    uint8_t hdr[16]; uint32_t mlen;
    if(plen > SY_MAX_MESSAGE-12u){seterr(c,"message too large");return -1;}
    mlen=(uint32_t)(12u+plen); put32(hdr,mlen);put16(hdr+4,SY_VERSION);put16(hdr+6,type);put32(hdr+8,ep);put32(hdr+12,flags);
    if(send_all(c->fd,hdr,sizeof(hdr))<0 || (plen && send_all(c->fd,(const uint8_t*)payload,plen)<0)){seterr(c,"socket send failed");return -1;} return 0;
}

static int recv_msg(sy_client_t *c,uint16_t *type,uint32_t *ep,uint32_t *flags,uint8_t **payload,size_t *plen){
    uint8_t lenb[4],h[12]; uint32_t mlen; uint16_t ver; uint8_t *p=NULL;
    if(recv_all(c->fd,lenb,4)<0){seterr(c,"socket receive failed");return -1;} mlen=get32(lenb);
    if(mlen<12u || mlen>SY_MAX_MESSAGE){seterr(c,"invalid Switchyard message length");return -1;}
    if(recv_all(c->fd,h,12)<0){seterr(c,"short Switchyard header");return -1;} ver=get16(h); if(ver!=SY_VERSION){seterr(c,"unsupported Switchyard protocol version");return -1;}
    *type=get16(h+2);*ep=get32(h+4);*flags=get32(h+8);*plen=mlen-12u;
    if(*plen){p=(uint8_t*)malloc(*plen+1u);if(!p){seterr(c,"out of memory");return -1;}if(recv_all(c->fd,p,*plen)<0){free(p);seterr(c,"short Switchyard payload");return -1;}p[*plen]=0;}
    *payload=p; return 0;
}

static int json_string(const char *json,const char *key,char *out,size_t cap){ char pat[80],*p,*q; if(!json||!key||!out||cap==0)return -1; snprintf(pat,sizeof(pat),"\"%s\"",key);p=strstr((char*)json,pat);if(!p)return -1;p=strchr(p+strlen(pat),':');if(!p)return -1;p++;while(*p==' '||*p=='\t')p++;if(*p!='\"')return -1;p++;q=strchr(p,'\"');if(!q||(size_t)(q-p)>=cap)return -1;memcpy(out,p,(size_t)(q-p));out[q-p]=0;return 0; }
static int json_u32(const char *json,const char *key,uint32_t *out){ char pat[80],*p,*end; unsigned long v; snprintf(pat,sizeof(pat),"\"%s\"",key);p=strstr((char*)json,pat);if(!p)return -1;p=strchr(p+strlen(pat),':');if(!p)return -1;v=strtoul(p+1,&end,10);if(end==p+1||v>0xffffffffUL)return -1;*out=(uint32_t)v;return 0; }

int sy_mac_parse(const char *s,uint8_t m[6]){ unsigned x[6];int n=0;if(!s||!m)return -1;if(sscanf(s,"%2x:%2x:%2x:%2x:%2x:%2x%n",&x[0],&x[1],&x[2],&x[3],&x[4],&x[5],&n)!=6||s[n]!=0)return -1;for(int i=0;i<6;i++)m[i]=(uint8_t)x[i];return 0; }
void sy_mac_format(const uint8_t m[6],char out[18]){snprintf(out,18,"%02x:%02x:%02x:%02x:%02x:%02x",m[0],m[1],m[2],m[3],m[4],m[5]);}

sy_client_t *sy_open(const char *host,uint16_t port,const char *client_name){
    struct addrinfo hints,*ai=NULL,*p; char service[16],hello[192]; sy_client_t *c; uint16_t t;uint32_t ep,fl;uint8_t *pl=NULL;size_t pn;
    if (!host || !client_name) return NULL;
    if (sockets_init() < 0) return NULL;
    c=(sy_client_t*)calloc(1,sizeof(*c));
    if (!c) return NULL;
    c->fd=SY_BAD_SOCKET;
    memset(&hints,0,sizeof(hints));hints.ai_family=AF_UNSPEC;hints.ai_socktype=SOCK_STREAM;snprintf(service,sizeof(service),"%u",(unsigned)port);
    if(getaddrinfo(host,service,&hints,&ai)!=0){seterr(c,"cannot resolve Switchyard host");return c;}
    for(p=ai;p;p=p->ai_next){c->fd=socket(p->ai_family,p->ai_socktype,p->ai_protocol);if(c->fd==SY_BAD_SOCKET)continue;if(connect(c->fd,p->ai_addr,(int)p->ai_addrlen)==0)break;sy_sock_close(c->fd);c->fd=SY_BAD_SOCKET;}freeaddrinfo(ai);
    if(c->fd==SY_BAD_SOCKET){seterr(c,"cannot connect to Switchyard");return c;}
    snprintf(hello,sizeof(hello),"{\"client_name\":\"%s\"}",client_name);if(send_msg(c,SY_HELLO,0,0,hello,strlen(hello))<0)return c;
    if (recv_msg(c,&t,&ep,&fl,&pl,&pn)<0) return c;
    if (t!=SY_WELCOME) { free(pl); seterr(c,"Switchyard did not send WELCOME"); return c; }
    free(pl); c->error[0]=0; return c;
}
void sy_close(sy_client_t *c){if(!c)return;if(c->fd!=SY_BAD_SOCKET)sy_sock_close(c->fd);free(c);}
const char *sy_error(const sy_client_t *c){return c?c->error:"no client";}

static int expect_endpoint(sy_client_t *c,uint16_t wanted,sy_endpoint_t *out){uint16_t t;uint32_t ep,fl;uint8_t *p=NULL;size_t n;char macs[32];if(recv_msg(c,&t,&ep,&fl,&p,&n)<0)return -1;if(t==SY_ERROR){seterr(c,p?(char*)p:"Switchyard error");free(p);return -1;}if(t!=wanted||!p||json_u32((char*)p,"endpoint_id",&out->endpoint_id)<0||json_string((char*)p,"name",out->name,sizeof(out->name))<0||json_string((char*)p,"mac",macs,sizeof(macs))<0||sy_mac_parse(macs,out->mac)<0){free(p);seterr(c,"invalid endpoint reply");return -1;}free(p);return 0;}
int sy_endpoint_create(sy_client_t *c,const char *name,const uint8_t mac[6],sy_endpoint_t *out){char j[256],m[18];if(!c||!name||!out)return -1;if(mac){sy_mac_format(mac,m);snprintf(j,sizeof(j),"{\"name\":\"%s\",\"mac\":\"%s\"}",name,m);}else snprintf(j,sizeof(j),"{\"name\":\"%s\"}",name);if(send_msg(c,SY_ENDPOINT_CREATE,0,0,j,strlen(j))<0)return -1;return expect_endpoint(c,SY_ENDPOINT_CREATED,out);}
int sy_endpoint_lookup(sy_client_t *c,const char *name,sy_endpoint_t *out){char j[160];if(!c||!name||!out)return -1;snprintf(j,sizeof(j),"{\"name\":\"%s\"}",name);if(send_msg(c,SY_ENDPOINT_LOOKUP,0,0,j,strlen(j))<0)return -1;return expect_endpoint(c,SY_ENDPOINT_INFO,out);}
int sy_subscribe(sy_client_t *c,uint32_t id,int promisc){char j[128];uint16_t t;uint32_t ep,fl;uint8_t *p=NULL;size_t n;snprintf(j,sizeof(j),"{\"endpoint_id\":%u,\"promisc\":%s}",(unsigned)id,promisc?"true":"false");if(send_msg(c,SY_SUBSCRIBE,id,promisc?SY_FLAG_PROMISC:0,j,strlen(j))<0)return -1;if(recv_msg(c,&t,&ep,&fl,&p,&n)<0)return -1;if(t==SY_ERROR){seterr(c,p?(char*)p:"Switchyard error");free(p);return -1;}free(p);if(t!=SY_SUBSCRIBED){seterr(c,"expected SUBSCRIBED");return -1;}return 0;}
int sy_send(sy_client_t *c,uint32_t id,const void *f,size_t n){if(!c||!f||n<14||n>SY_MAX_FRAME){if(c)seterr(c,"invalid Ethernet frame");return -1;}return send_msg(c,SY_PACKET_OUT,id,0,f,n);}
int sy_recv(sy_client_t *c,uint32_t *id,void *frame,size_t cap,size_t *flen,int timeout_ms){fd_set rf;struct timeval tv,*ptv=NULL;uint16_t t;uint32_t ep,fl;uint8_t *p=NULL;size_t n;if(!c||!frame||!flen)return -1;FD_ZERO(&rf);FD_SET(c->fd,&rf);if(timeout_ms>=0){tv.tv_sec=timeout_ms/1000;tv.tv_usec=(timeout_ms%1000)*1000;ptv=&tv;}int r=select((int)c->fd+1,&rf,NULL,NULL,ptv);if(r==0)return 0;if(r<0){seterr(c,"select failed");return -1;}if(recv_msg(c,&t,&ep,&fl,&p,&n)<0)return -1;if(t==SY_ERROR){seterr(c,p?(char*)p:"Switchyard error");free(p);return -1;}if(t!=SY_PACKET_IN){free(p);seterr(c,"unexpected control message while receiving frame");return -1;}if(n>cap){free(p);seterr(c,"receive buffer too small");return -1;}memcpy(frame,p,n);free(p);*flen=n;if(id)*id=ep;return 1;}

#include "sy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_TYPE 0x88B5
static void usage(const char *p){fprintf(stderr,"usage:\n  %s listen [host] [mac]\n  %s send [host] [dst-mac] [src-mac]\n",p,p);}
static void dump(const unsigned char *f,size_t n){char d[18],s[18];sy_mac_format(f,d);sy_mac_format(f+6,s);printf("RX %zu bytes\n",n);printf("dst %s\nsrc %s\ntype 0x%02x%02x\n",d,s,f[12],f[13]);if(n>14)printf("payload: %.*s\n",(int)(n-14),(const char*)f+14);}
int main(int argc,char **argv){
 const char *mode,*host;uint8_t mac[6],dst[6];sy_client_t *c;sy_endpoint_t ep;char ms[18];
 if(argc<2){usage(argv[0]);return 2;}mode=argv[1];host=argc>2?argv[2]:"127.0.0.1";
 if(strcmp(mode,"listen")==0){const char *mt=argc>3?argv[3]:"02:53:59:00:01:01";if(sy_mac_parse(mt,mac)<0){fprintf(stderr,"bad MAC\n");return 2;}c=sy_open(host,SY_DEFAULT_PORT,"libsy-listener");if(!c||*sy_error(c)){fprintf(stderr,"connect: %s\n",c?sy_error(c):"allocation failed");sy_close(c);return 1;}if(sy_endpoint_create(c,"c-receiver",mac,&ep)<0||sy_subscribe(c,ep.endpoint_id,0)<0){fprintf(stderr,"setup: %s\n",sy_error(c));sy_close(c);return 1;}sy_mac_format(ep.mac,ms);printf("Connected to Switchyard protocol v1\nEndpoint: %s\nMAC: %s\nSubscribed\nRX ready\n",ep.name,ms);fflush(stdout);unsigned char f[2048];size_t n=0;uint32_t id=0;int r=sy_recv(c,&id,f,sizeof(f),&n,-1);if(r!=1){fprintf(stderr,"recv: %s\n",sy_error(c));sy_close(c);return 1;}dump(f,n);if(n>=14 && f[12]==(TEST_TYPE>>8) && f[13]==(TEST_TYPE&255) && n>=30 && memcmp(f+14,"HELLO FROM LIBSY",16)==0)puts("PASS");else puts("FAIL");sy_close(c);return 0;
 }
 if(strcmp(mode,"send")==0){const char *dt=argc>3?argv[3]:"02:53:59:00:01:01";const char *st=argc>4?argv[4]:"02:53:59:00:01:02";if(sy_mac_parse(dt,dst)<0||sy_mac_parse(st,mac)<0){fprintf(stderr,"bad MAC\n");return 2;}c=sy_open(host,SY_DEFAULT_PORT,"libsy-sender");if(!c||*sy_error(c)){fprintf(stderr,"connect: %s\n",c?sy_error(c):"allocation failed");sy_close(c);return 1;}if(sy_endpoint_create(c,"c-sender",mac,&ep)<0){fprintf(stderr,"setup: %s\n",sy_error(c));sy_close(c);return 1;}unsigned char f[64]={0};memcpy(f,dst,6);memcpy(f+6,mac,6);f[12]=TEST_TYPE>>8;f[13]=TEST_TYPE&255;memcpy(f+14,"HELLO FROM LIBSY",16);if(sy_send(c,ep.endpoint_id,f,60)<0){fprintf(stderr,"send: %s\n",sy_error(c));sy_close(c);return 1;}sy_mac_format(ep.mac,ms);printf("Connected to Switchyard protocol v1\nEndpoint: %s\nMAC: %s\nTX 60 bytes\npayload: HELLO FROM LIBSY\nPASS\n",ep.name,ms);sy_close(c);return 0;}
 usage(argv[0]);return 2;
}

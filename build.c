#include<stdio.h>
#include<stdint.h>
#include<sys/time.h>
#include "build.h"
#include "crc_16.h"


size_t build(uint8_t type,uint8_t seq,const uint8_t *load,size_t datalen,uint8_t *out,size_t out_cup){
    size_t need = 8+datalen;
    if(out_cup < need) return 0;
    size_t n=0;
    out[n++]=0XA5;
    out[n++]=0X5A;
    out[n++]=0X03;
    out[n++]=type;
    out[n++]=seq;
    out[n++]=datalen;
    for(size_t i=0;i<datalen;i++){
        out[n++]=load[i];
    }
    uint8_t crc[2];
    crc_16(out,n,crc);
    out[n++]=crc[0];
    out[n++]=crc[1];
    return n;
}
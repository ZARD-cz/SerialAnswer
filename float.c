#include<stdio.h>
#include<stdint.h>
#include<string.h>
#include "float.h"

void pack_float(float x,uint8_t data[4]){
    uint32_t xx;
    memcpy(&xx,&x,sizeof(x));
    for(int i=0;i<4;i++){
        data[i]=(uint8_t)(xx &  0X000000FF);
        xx=xx>>8;
    }
}

float unpack_float(const uint8_t data[4]){
    uint32_t x=0;
    for(int i=0;i<4;i++){
        x=x | ((uint32_t)data[i]<<8*i);
    }
    float xx;
    memcpy(&xx,&x,sizeof(xx));
    return xx;
}

static uint16_t collect_uint16(const uint8_t* data){
    return (uint16_t)(data[0] | ((uint16_t)data[1]<<8));
}

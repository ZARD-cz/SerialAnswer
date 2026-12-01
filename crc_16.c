#include<stdio.h>
#include<stdint.h>
#include "crc_16.h"

void crc_16(const uint8_t *data,size_t len,uint8_t *out){
    uint16_t crc = 0xFFFF;
    for(size_t i=2;i<len;i++){
        crc ^= (data[i]<<8);
        for(int j=0;j<8;j++){
        if(crc>=0X8000){
            crc = ((uint16_t)crc<<1)^0x1021;
        }else crc = (uint16_t)crc <<1;
        }
    }
    out[0]=(uint8_t)(crc&0XFF);
    out[1]=(uint8_t)((crc>>8)&0XFF);
}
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




int main(){        //5A   A5   03   接口 序号  len                      crc:,0x1E,0xD9
    uint8_t data[]={0xA5,0X5A,0x03,0X20,0x29,0x04,0x00,0x00,0xB4,0x42};
    uint8_t crcout[2];
    crc_16(data,sizeof(data),crcout);
    printf("crc: 0x%02X\n 0x%02X\n",crcout[0],crcout[1]);
    return 0;
}
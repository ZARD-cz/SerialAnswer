#include<stdio.h>
#include<stdint.h>
#include "crc_16.h"

uint16_t crc_16(const uint8_t *data,size_t len){
    len = len-2;
    uint16_t crc = 0xFFFF;
    for(size_t i=2;i<len;i++){
        crc ^= (data[i]<<8);
        for(int j=0;j<8;j++){
        if(crc>=0X8000){
            crc = ((uint16_t)crc<<1)^0x1021;
        }else crc = (uint16_t)crc <<1;
        }
    }
    return crc;
}




int main(){        //5A   A5   03   接口 序号  len  
    uint8_t data[]={0xA5,0X5A,0x03,0X20,0x29,0x04,0x00,0x00,0xB4,0x42,0x1E,0xD9};
    uint16_t crc = crc_16(data,sizeof(data));
    printf("crc16: 0x%04X\n",crc);
    return 0;
}
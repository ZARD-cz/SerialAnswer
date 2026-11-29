#include<stdio.h>
#include<stdint.h>

uint16_t crc_16(const uint8_t *data,size_t len){
    uint16_t crc = 0xFFFF;
    for(size_t i=0;i<len;i++){
        crc ^= (data[i]<<8);
        for(int j=0;j<8;j++){
        if(crc>=0X8000){
            crc = ((uint16_t)crc<<1)^0x1021;
        }else crc = (uint16_t)crc <<1;
        }
    }
    return crc;
}




int main(){
    uint8_t data[]={0xA5,0X5A,0x03,0X20,0x29,0x04,0x00,0x00,0xB4,0x42};
    uint16_t crc = crc_16(data+2,sizeof(data)-2);
    printf("crc16: 0x%04X\n",crc);
    return 0;
}
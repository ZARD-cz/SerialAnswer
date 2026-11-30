#include<stdio.h>
#include<stdint.h>
#include<string.h>

float unpack_float(const uint8_t data[4]){
    uint32_t x=0;
    for(int i=0;i<4;i++){
        x=x | ((uint32_t)data[i]<<(8*i));
    }
    float xx;
    memcpy(&xx,&x,sizeof(xx));
    return xx;
}

void pack_float(float x,uint8_t data[4]){
    uint32_t xx;
    memcpy(&xx,&x,sizeof(x));
    for(int i=0;i<4;i++){
        data[i]=(uint8_t)(xx &  0X000000FF);
        xx=xx>>8;
    }
}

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


size_t build(uint8_t type,uint8_t seq,const uint8_t *data,size_t datalen,uint8_t *out,size_t out_cup){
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
        out[n++]=data[i];
    }
    uint8_t crc[2];
    crc_16(out,n,crc);
    out[n++]=crc[0];
    out[n++]=crc[1];
    return n;
}


int main(){
    uint8_t out[128];
    size_t n;
    uint8_t type,seq;
    size_t datalen;
    uint8_t anglex[4];
    float angle;
    printf("依次输入type,seq,angle\n");
    scanf("%X %X %f",&type,&seq,&angle);
    switch(type){
        case 0x02 : {datalen = 18;
                    break;}
        case 0x20 : {datalen = 9;
                    break;}
        case 0x01 : {datalen = 19;
                    break;}
        case 0x30 : {datalen = 18;
                    break;}
        case 0x03 : {datalen = 14;
                    break;}
        case 0x40 : {datalen = 12;
                    break;}
        default : return 1;
    }//未包括：观测底片 应答状态码
    pack_float(angle,anglex);
    n=build(type,seq,anglex,4,out,sizeof(out));
    for(int i=0;i<n;i++){
        printf("%02X ",out[i]);
    }
    return 0;
}
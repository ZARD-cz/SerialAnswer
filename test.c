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



/*int main(){
    uint8_t data[4]={0x00,0x00,0xb4,0x42};
    printf("%.2f",(float)unpack_float(data));
    return 0;
}*/


int main(){
    float a=90.00;
    uint8_t data[4];
    pack_float(a,data);
    for(int i=0;i<4;i++){
    printf("0X%02x\n",data[i]);}
    return 0;
}

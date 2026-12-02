#include<stdio.h>
#include<stdint.h>
#include<stddef.h>
#include<string.h>
#include "crc_16.h"
#include "collect.h"

size_t collect_data(uint8_t *data,size_t len,uint8_t *out,
    size_t out_cup,size_t *remove){
    *remove = 0;
    uint8_t* p= data;
    size_t n = len;
    size_t look =0;
    while(n>=2){
    size_t i=0;
    int a=0;
        for(i=0;i+1<n;i++){
            if(p[i]==0xA5 && p[i+1]==0X5A){
                a++;
                break;
            }
        }
        if(a!=1){
            if(p[n-1]==0XA5){
                look+=n-1;
            }else look+=n;
            *remove = look;
            return 0;
        }
        p=p+i;
        n=n-i;
        look = look+i;

        if(n<6){
            *remove = look;
            return 0;
        }

        uint8_t lendt = p[5];
        if(lendt > 64){
            ++p;
            --n;
            ++look;
            continue;
        }

        size_t need = 8 +(size_t)lendt;
        if(n<need){
            *remove = look;
            return 0;
        }

        uint8_t crc1 = p[6+lendt];
        uint8_t crc2 = p[7+lendt];
        uint8_t crc[2];
        crc_16(p,6+lendt,crc);
        if(crc1!=crc[0] || crc2!=crc[1]){
            ++p;
            --n;
            ++look;
            continue; 
        }

        if(out_cup<need){
            *remove = look;
            return 0;
        }

        memcpy(out,p,need);
        *remove = look+need;
        return need;
    }
    if(n==1 && p[0]!=0XA5) ++look;
    *remove = look;
    return 0;
}
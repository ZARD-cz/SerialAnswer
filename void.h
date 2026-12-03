#ifndef VOID_H_
#define VOID_H_

#define _DEFAULT_SOURCE
#include<stdio.h>
#include<stdint.h>
#include<stddef.h>
#include<sys/time.h>
#include<stdio.h>
#include<stdint.h>
#include<string.h>
#include <errno.h>
#include<termios.h>
#include<fcntl.h>
#include<unistd.h>
#include<stdio.h>
#include<stdint.h>
#include<stdio.h>
#include<stdint.h>
#include<string.h>

size_t build(uint8_t type,uint8_t seq,const uint8_t *load,size_t datalen,uint8_t *out,size_t out_cup);
int set_uart(const char *path);
void pack_float(float x,uint8_t data[4]);
float unpack_float(const uint8_t data[4]);
uint16_t collect_uint16(const uint8_t* data);
void crc_16(const uint8_t *data,size_t len,uint8_t *out);
size_t collect_data(uint8_t *data,size_t len,uint8_t *out,size_t out_cup,size_t *remove);


#endif // VOID_H_
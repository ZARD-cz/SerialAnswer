#ifndef VOID_H_
#define VOID_H_

#define _DEFAULT_SOURCE
#include<stdio.h>
#include<stdint.h>
#include<stddef.h>
#include<sys/time.h>
#include<string.h>
#include <errno.h>
#include<termios.h>
#include<fcntl.h>
#include<unistd.h>
#include <poll.h>
#include<math.h>
#include<time.h>

extern int fd;
extern uint8_t seq;
extern uint8_t rec_buf[256];
extern size_t recbuf_len;

size_t build(uint8_t type,uint8_t seq,const uint8_t *load,size_t datalen,uint8_t *out,size_t out_cup);
int set_uart(const char *path);
void pack_float(float x,uint8_t data[4]);
float unpack_float(const uint8_t data[4]);
uint16_t collect_uint16(const uint8_t* data);
void crc_16(const uint8_t *data,size_t len,uint8_t *out);
size_t collect_data(uint8_t *data,size_t len,uint8_t *out,size_t out_cup,size_t *remove);
int send_cmd(uint8_t type,const void* load,uint8_t len,uint8_t*out);
int direct(int ticks,float rate , uint8_t *samp);
#endif // VOID_H_
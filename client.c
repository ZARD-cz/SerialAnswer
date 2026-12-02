#include<stdio.h>
#include<stdint.h>
#include<stddef.h>
#include<sys/time.h>
#include<string.h>
#include<poll.h>
#include "crc_16.h"
#include "collect.h"
#include "client.h"
#include "build.h"

static uint8_t g_seq = 0;
static uint8_t g_data[4096];
static size_t g_len =0;
static int  g_fd   = -1; 

static long now_ms(void){
    struct timeval tv;
    gettimeofday(&tv,NULL);
    return (long)(tv.tv_sec*1000+tv.tv_usec/1000);
}

static int frame(uint8_t *out,size_t *flen){
    size_t remove =0;
    size_t n = collect_data(g_data,g_len,out,128,&remove);

    if(remove>0){
        if(remove > g_len)remove = g_len;
        memmove(g_data,g_data + remove,g_len - remove);
        g_len -= remove;
    }

    if(n>0){
        *flen = n;
        return 0;
    }
    return 0;
}

int client_connect(const char *path){
    g_fd = setuart(path);
    if(g_fd<0){
        return -1;
    }
    g_len = 0;
    g_seq = 0;
    return 0;
}

void client_disconnect(void){
    if(g_fd>=0){
        close(g_fd);
        g_fd = -1;
    }
}

static int rec_reply(uint8_t seq,uint8_t target_type,
    reply *out,int timeout_ms){
    long end = now_ms() + timeout_ms;
    uint8_t buf[256];
    uint8_t frame_buf[128];
    
    while(now_ms()<end){
        long left_time =end -now_ms();
        if(left_time<=0) break;

        struct pollfd pio;
        pio.fd = g_fd;
        pio.events = POLLIN;
        pio.revents = 0;
        int a = poll(&pio,1,left_time);

        if(a>0 && (pio.revents & POLLIN)){
            ssize_t n = read(g_fd,buf,sizeof(buf));
            if(g_len + (size_t)n > sizeof(g_data)){
                size_t remove = g_len + (size_t)n - sizeof(g_data);
                memmove(g_data,g_data + remove,g_len -remove);
                g_len +=(size_t)n;
            }
        }
    }

    size_t flen;
    uint8_t t;
    uint8_t lendata;
    while (frame(frame_buf,&flen)){
        if(flen<8) continue;
        t = frame_buf[3];
        lendata = frame_buf[5];

        if(frame_buf[4]!=seq)   continue;

        if(t!=target_type && t!= 0X80)     continue;
    }

    memset(out,0,sizeof(*out));
    out -> type = t;
    out -> seq = seq;
    out -> len = lendata;

    if(lendata > MAX_PAYLOAD) lendata = MAX_PAYLOAD;
    memcpy(out->data,frame_buf + 6,lendata);

    return 0;
}

int client_exchange(uint8_t g_seq,const uint8_t * load,size_t datalen,
    uint8_t target_type, reply *out){
        if(g_fd < 0) return 0;

        uint8_t buf[128];
        size_t n = build(target_type,g_seq,load,datalen,buf,sizeof(buf));
        if(n==0) return 0;

        for(int i=0 ; i<MAX_RETRY; i++){
            ssize_t w = write(g_fd,buf,n);
            if(w<0) return 0;

            if(rec_reply(g_seq,target_type,out,1000)==0){
                return 1;
            }
        }
        return 0;
    }

int read_nameplate(nameplate *out){
        reply r;
        if(!client_exchange(0X01,NULL,0,0X81,&r))return 0;
        if(r.type != 0X81 || r.len <20)return 0;

        out-> id = collect_uint16(r.data);
        out -> raw_angle[0] = unpack_float(r.data + 2);
        out -> raw_angle[1] = unpack_float(r.data + 6);
        out -> raw_angle[2] = unpack_float(r.data + 10);
        out -> rate = unpack_float(r.data + 14);
        out -> shreshold = collect_uint16(r.data + 18);
        return 1;
}

int read_note(note *out){
    reply r;
    if(!client_exchange(0X03,NULL,0,0X83,&r))return 0;
    if(r.type != 0X83 || r.len < 14)return 0;

    out -> look_maxangle[0] =   collect_uint16(r.data);
    out -> look_maxangle[1] =   collect_uint16(r.data + 2);
    out -> look_maxangle[2] =   collect_uint16(r.data + 4);
    out -> record_maxangle[0] = collect_uint16(r.data + 6);
    out -> record_maxangle[1] = collect_uint16(r.data + 8);
    out -> record_maxangle[2] = collect_uint16(r.data + 10);
    out -> repire = r.data[12];
    out -> turn = r.data[13];
    return 1;
}


int get_sample(sampling *out){
    reply r;
    if(!client_exchange(0X02,NULL,0,0X82,&r))return 0;
    if(r.type != 0X82 || r.len < 18)return 0;

    out -> id = collect_uint16(r.data);
    out -> current_angle = unpack_float(r.data + 2);
    out -> target_angle = unpack_float(r.data + 6);
    out -> light[0] = collect_uint16(r.data + 10);
    out -> light[1] = collect_uint16(r.data + 12);
    out -> light[2] = collect_uint16(r.data + 14);
    out -> moving = r.data[16];
    out -> repair = r.data[17];
    return 1;
}

int set_direct(direct *in){
    uint8_t f[4];
    pack_float(in->target_angle,f);
    reply r;
    if(!client_exchange(0X04,f,4,0XA0,&r)) return 0;

    return r.type == 0XA0 && r.len >=9;
}

int get_track(const track *in,int n, reply *out){
    if(n<1 || n>7) return 0;

    uint8_t load[64];
    size_t k=0;
    load[k++] = (uint8_t)n;
    for(int i=0;i<n;i++){
        load[k++]= (uint8_t)(in[i].sample & 0XFF);
        load[k++]= (uint8_t)(in[i].sample >> 8);
        load[k++]= in[i].road;

        uint8_t f[4];
        pack_float(in[i].current_angle,f);
        memcpy(load + k,f,4);
        k+=4;

        load[k++] = (uint8_t)(in[i].light & 0XFF);
        load[k++] = (uint8_t)(in[i].light >> 8);
    }
    if(!client_exchange(0X30,load,k,0X80,out)) return 0;
    if(out->type != 0X80 || out->len < 3) return 0;

    return out->data[1] == 0X00;
}

int confirm_gate(reply *out){
    if(!client_exchange(0X40,NULL,0,0X80,out))return 0;
    return out-> type ==0X80 && out->len >=3;
}

int wait_ready(sampling *out,int timeout_ms){
    int waited = 0;
    while(waited < timeout_ms){
        if(!get_sample(out)) return 0;

        if(out->moving == 0){
            usleep(80*1000);
            return get_sample(out);
        }
    usleep(30 * 1000);
    waited +=30;
    }
    return 0;
}


#define _POSIX_C_SOURCE 199309L
#include "void.h"

int64_t now_ms(void){
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec /1000000;
}

void sleep_ms(int ms){
    if(ms<=0) return ;
    struct timespec t = {ms / 1000,(ms%1000)*1000000L};
    while(nanosleep(&t,&t)<0 && errno == EINTR){}
}

int send_cmd(uint8_t type,const void* load,uint8_t len,uint8_t*out){
    uint8_t tx[72];
    uint8_t cur_seq = seq++;


    size_t tx_len=build(type,cur_seq,(const uint8_t* )load,len,tx,sizeof(tx));
    if(tx_len == 0)return 0;
    for(size_t i=0;i<6;i++){
        size_t sent = 0;
        while(sent < tx_len){
            ssize_t w = write(fd,tx+sent , tx_len - sent);
            if(w>0)sent += (size_t)w;
        }

        int64_t end = now_ms()+300;
        for(;;){
            uint8_t frame[72];
            size_t used = 0;

            size_t flen = collect_data(rec_buf,recbuf_len,frame,sizeof(frame),&used);

            if(used>0){
                memmove(rec_buf,rec_buf+used,recbuf_len - used);
                recbuf_len -= used;
            }

            if(flen>0 &&frame[2] ==0X03 &&frame[4] == cur_seq){
                uint8_t rectype = frame[3];
                uint8_t reclen = frame[5];

                if(rectype == (type|0X80)){
                    memcpy(out,frame,flen);
                    return 1;
                }


                if(rectype == 0X80 && reclen ==3 &&frame[6]==type){
                    memcpy(out,frame,flen);
                    return (int)(frame[7]==0X00);
                }
            }

            if(flen>0) continue;

            int64_t rem = end - now_ms();
            if(rem <=0) break;

            struct pollfd pfd = { .fd = fd, .events = POLLIN };
            if (poll(&pfd, 1, (int)rem) > 0) {
                ssize_t r = read(fd, rec_buf + recbuf_len, sizeof(rec_buf) - recbuf_len);
                if (r > 0) recbuf_len += (size_t)r;
            }
        }
    }
    return 0;
}



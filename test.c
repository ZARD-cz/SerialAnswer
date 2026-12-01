#define _DEFAULT_SOURCE
#include<stdio.h>
#include<stdint.h>
#include<string.h>
#include <errno.h>
#include<termios.h>
#include<fcntl.h>
#include<unistd.h>


int set_uart(const char *path){
    int fd = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        return -1;
    }
    struct termios tio;
    if (tcgetattr(fd, &tio) != 0) {
        close(fd);
        return -1;
    }    
    cfmakeraw(&tio);
    tio.c_cflag &= ~CSIZE;
    tio.c_cflag |= CS8;
    tio.c_cflag &= ~PARENB;
    tio.c_cflag &= ~CSTOPB;
    tio.c_cflag |= CREAD | CLOCAL;    
    tio.c_cflag &= ~CRTSCTS;
    tio.c_iflag &= ~(IXON | IXOFF | IXANY);
    tio.c_cc[VMIN] = 0;
    tio.c_cc[VTIME] = 0;
    cfsetispeed(&tio,B115200);
    cfsetospeed(&tio,B115200);
    if (tcsetattr(fd,TCSANOW,&tio) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}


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


size_t collect_data(uint8_t *data,size_t len,uint8_t *out,size_t out_cup,size_t *remove){
    *remove = 0;
    uint8_t* p= data;
    size_t n = len;
    size_t look =0;
    while(n>=2){
    int i=0;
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

/* 测头取样回条解析（手册第 65-84 行，TYPE=0x82，应答载荷 18 字节） */
static void parse_sample(const uint8_t *f, size_t flen)
{
    /* f[0..1]=A5 5A, f[2]=03, f[3]=TYPE(0x82), f[4]=SEQ, f[5]=LEN(18) */
    if (flen < 8 || f[3] != 0x82 || f[5] != 18) {
        printf("回条不是测头取样应答（TYPE=%02X LEN=%u）\n", f[3], f[5]);
        return;
    }
    const uint8_t *d = f + 6;   /* DATA 起点 */
    uint16_t sample = (uint16_t)(d[0] | ((uint16_t)d[1] << 8));
    float measured = unpack_float(d + 2);   /* 青针实测角 */
    float target   = unpack_float(d + 6);   /* 金游标目标角 */
    uint16_t i1 = (uint16_t)(d[10] | ((uint16_t)d[11] << 8));
    uint16_t i2 = (uint16_t)(d[12] | ((uint16_t)d[13] << 8));
    uint16_t i3 = (uint16_t)(d[14] | ((uint16_t)d[15] << 8));
    uint8_t moving = d[16];                 /* 0 停稳 1 转动中 */
    uint8_t repair = d[17];                 /* 修复刻度 0..100 */

    printf("\n=== 测头取样回条 ===\n");
    printf("原始帧(%zu字节): ", flen);
    for (size_t i = 0; i < flen; i++) printf("%02X ", f[i]);
    printf("\n");
    printf("样本号   = %u\n", sample);
    printf("实测角   = %.1f°\n", measured);
    printf("目标角   = %.1f°\n", target);
    printf("光强1/2/3= %u / %u / %u\n", i1, i2, i3);
    printf("状态     = %s\n", moving ? "转动中" : "已停稳");
    printf("修复刻度 = %u\n", repair);
}

int main(void)
{
    int fd = set_uart("/dev/pts/4");
    if (fd < 0) {
        fprintf(stderr, "打开串口失败：请确认仪器已启动且路径正确\n");
        return 1;
    }
    printf("串口已打开: /dev/pts/4\n");

    /* 测头取样请求：TYPE=0x02，载荷为空(LEN=0) */
    uint8_t seq = 1;
    uint8_t req[8];
    size_t req_len = build(0x02, seq, NULL, 0, req, sizeof(req));
    printf("发出请求(%zu字节): ", req_len);
    for (size_t i = 0; i < req_len; i++) printf("%02X ", req[i]);
    printf("\n");
    ssize_t w = write(fd, req, req_len);
    if (w < 0) { perror("写失败"); close(fd); return 1; }

    /* 收字节，攒够一次回条（26字节）就解析 */
    uint8_t rec[256];
    size_t total = 0;
    for (int i = 0; i < 500; ++i) {
        ssize_t r = read(fd, rec + total, sizeof(rec) - total);
        if (r > 0) {
            total += (size_t)r;
            if (total >= 26) break;          /* 一张回条 8+18=26 字节 */
        } else if (r < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("读取失败");
            break;
        }
        usleep(1000);
    }
    printf("共收到 %zu 字节\n", total);

    /* 切帧：返回帧长 flen，remove 是吞掉的前缀 */
    uint8_t frame[128];
    size_t remove = 0;
    size_t flen = collect_data(rec, total, frame, sizeof(frame), &remove);
    printf("切帧返回帧长=%zu，消费前缀=%zu\n", flen, remove);

    if (flen > 0) {
        parse_sample(frame, flen);
    } else {
        printf("没切出完整帧（半帧/CRC不对/超时）\n");
    }

    close(fd);
    return 0;
}

#include<stdio.h>
#include<termios.h>
#include<string.h>
#include<fcntl.h>
#include<unistd.h>
#include<errno.h>
#include<stdint.h>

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



int main(){
    int fd = set_uart("/dev/pts/5");
    if (fd < 0) {
        fprintf(stderr, "Failed to set UART\n");
        return -1;
    }
    const uint8_t data[]= {0xA5,0X5A,0x03,0X02,0x31,0x00,0xD8,0X47};
    int n=write(fd, data, sizeof(data));
    printf("n=%d\n", n);
    if(n<0) printf("写入失败");
    int reclen=0;
    switch(data[5]){
        case 0x02 : {reclen = 18;
                    break;}
        case 0x20 : {reclen = 9;
                    break;}
        case 0x01 : {reclen = 19;
                    break;}
        case 0x30 : {reclen = 18;
                    break;}
        case 0x03 : {reclen = 14;
                    break;}
        case 0x40 : {reclen = 12;
                    break;}
    }//未包括：观测底片 应答状态码

    uint8_t rec[256];
    int total = 0;
    for(int i=0;i<500;++i){
        int r = read(fd,rec + total,sizeof(rec) - total);
        if(r>0){
            total +=r;
            if(total >=reclen) break;
        }else if(r<0 && errno != EAGAIN && errno != EWOULDBLOCK){
            perror("读取失败");break;
        } 
        usleep(1000);
    }
    printf("收到%d的字节",total);
    for(int i=0;i<total;i++){
        printf("%02X ",rec[i]);
    }
    printf("\n");


    close(fd);
    return 0;
}

#define _DEFAULT_SOURCE
#include<stdio.h>
#include<termios.h>
#include<string.h>
#include<fcntl.h>
#include<unistd.h>
#include<stdint.h>
#include "setuart.h"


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
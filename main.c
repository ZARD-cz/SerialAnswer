#include<stdio.h>
#include<termios.h>
#include<string.h>
#include<fcntl.h>
#include<unistd.h>
#include<stdint.h>
#include "setuart.h"

int main(){
    int fd = set_uart("/dev/pts/5");
    if (fd < 0) {
        fprintf(stderr, "Failed to set UART\n");
        return -1;
    }
    const uint8_t data[]= {0xA5,0X5A,0x03,0X02,0x31,0x00,0xD8,0X47};
    int n=write(fd, data, sizeof(data));
    printf("n=%d\n", n);


    return 0;
}

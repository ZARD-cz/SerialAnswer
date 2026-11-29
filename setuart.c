#include<stdio.h>
#include<termios.h>
#include<string.h>
#include<fcntl.h>
#include<unistd.h>
#include<stdint.h>


int set_uart(const char *path){
    // 打开串口设备文件  open(设备文件路径，打开权限（读写模式）| 终端设备 | 非阻塞模式（不阻塞等待，遇到空数据时不会卡死）)
    int fd = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK);   
    if (fd < 0) {
        return -1;//代表open执行失败
    }
    struct termios tio;  //串口参数的结构体
    //tcgetattr函数获取fd的参数，存入tio
    if (tcgetattr(fd, &tio) != 0) {
        close(fd);
        return -1;
    }    
    cfmakeraw(&tio);   //设置串口为原始模式（不弹回输入，关闭换行，不识别快捷键输入）
    // &=+～ 强制位清零   |= 位设置（设为1）
    tio.c_cflag &= ~CSIZE; //清除 数据位的设置
    tio.c_cflag |= CS8;   //设置数据位为8位
    tio.c_cflag &= ~PARENB;  //清除 设置奇偶校验位
    tio.c_cflag &= ~CSTOPB;   // 清除 设置停止位为2位
    tio.c_cflag |= CREAD | CLOCAL;     //设置串口为可读模式，忽略调制解调器状态线
    tio.c_cflag &= ~CRTSCTS;  //清除 硬件流控
    tio.c_iflag &= ~(IXON | IXOFF | IXANY);  // 清除 软件流控
    tio.c_cc[VMIN] = 0; //设置最小接收字符数为0
    tio.c_cc[VTIME] = 0;  //设置接收字符的等待时间为0
    cfsetispeed(&tio,B115200);  //设置输入波特率为115200
    cfsetospeed(&tio,B115200);  //设置输出波特率为115200

    //将设置好的参数写入串口设备文件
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
    return 0;
}


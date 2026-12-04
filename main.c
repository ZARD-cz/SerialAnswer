#include "void.h"



int main(){
    fd = set_uart("/dev/pts/1");
    if(fd<0)return 1;

    uint8_t plate[72], samp[72] , note[72];
    if(!send_cmd(0x01,NULL,0,plate)) return 1;

    float rate  = unpack_float(plate + 20);
    uint16_t thresh  = collect_uint16(plate + 24);

    for(int ch = 0;ch<3;ch++){
        int ticks = (int)lroundf(unpack_float(plate + 8 + ch*4)*10.0f);
        if(!direct(ticks,rate,samp))return 1;
        uint16_t light = collect_uint16(samp +16+ch*2);

        if(light < thresh){
            int base =(int)lroundf(unpack_float(samp+8)*10.0f);
            int delta = (1000 - (int)light)/2;
            if(!direct(base+delta,rate,samp))return 1;
            light = collect_uint16(samp+16+ch*2);

            if(light < thresh){
                if(!direct(base - delta , rate , samp)) return 1;
                light = collect_uint16(samp + 16+ch*2);
            }
        }
        uint8_t track[10] = {1,samp[6],samp[7],(uint8_t)(ch +1)};
        memcpy(track + 4 , samp + 8 , 4);
        track[8] = light &0XFF;
        track[9] = light>>8;
        if(!send_cmd(0X30,track,10,note))return 1;
    }

    if(!send_cmd(0X03,NULL,0,note))return 1;
    for(int ch = 0;ch<3;ch++){
        if(collect_uint16(note +12+ch*2)<thresh)return 1;
    }

    if(send_cmd(0X40,NULL,0,note)) return 0;
    else return 1;
}
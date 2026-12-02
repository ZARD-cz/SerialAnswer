#include<stdio.h>
#include<termios.h>
#include<string.h>
#include<fcntl.h>
#include<unistd.h>
#include<errno.h>
#include<stdint.h>
#include<stddef.h>
#include<math.h>
#include "float.h"
#include "setuart.h"
#include "crc_16.h"
#include "build.h"
#include "collect.h"
#include "client.h"

int main(){
    if(client_connect("/dev/pts/4")<0){
        fprintf(stderr,"打开串口失败\n");
        return 1;
    }

    nameplate np;
    if(!read_nameplate(&np)){
        fprintf(stderr,"读取铭牌信息失败\n");
        client_disconnect();
        return 1;
    }

    sampling look;
    track tr;
    
    for(int ch=0;ch<3;ch++){
        float raw;
        if(ch == 1) raw = np.raw_angle[0];
        else if(ch == 2) raw = np.raw_angle[1];
        else raw = np.raw_angle[2];
        if(!search_peak(ch,raw,np.shreshold,&look)){
            fprintf(stderr,"找峰失败\n");
            client_disconnect();
            return 1;
        }
        tr.sample = look.id;
        tr.road = ch;
        tr.current_angle = look.current_angle;
        tr.light = light_of(&look,ch);
        reply r;
        if(!gettrack(&tr,1,&r)){
        client_disconnect();
        return 1;
        }
    }
    note note;
    if(!read_note(&note)){
        client_disconnect();
        return 1;
    }

    if(note.record_maxangle[0] < np.shreshold || note.record_maxangle[1] < np.shreshold || note.record_maxangle[2] < np.shreshold){
        client_disconnect();
        return 1;
    }
    if(note.turn){
        printf("success");
        client_disconnect();
        return 0;
    }

    reply r;
    if(!confirm(&r)){
        client_disconnect();
        return 1;
    }

    read_note(&note);

    client_disconnect();

    return 0;
}
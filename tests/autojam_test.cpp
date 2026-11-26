#include "../firmware/autojam/engine.h"
#include <cassert>
#include <cstring>
#include <cstdio>

int main() {
    for(int style=0;style<14;style++) {
        aj_init();aj_config(style,7,0,0,1,100);aj_transport(1,1);aj_bar();
        aj_record(1);
        aj_key(67,1,1,100,100,0);aj_key(67,1,0,500,100,4);
        aj_key(69,2,1,1304,100,12);aj_key(69,2,0,2101,100,4);
        aj_record(2110);
        uint8_t notes[8][4]={};
        assert(aj_export(notes)==2 && notes[0][3]==16 && notes[1][0]==12 && notes[1][3]==32);
        bool lead=false,bass=false,drum=false,harmony=false;
        for(int bar=0;bar<8;bar++){
            aj_bar();
            for(int s=0;s<16;s++){aj_beat b;aj_step(s,&b);lead|=b.lead.velocity!=0;
                bass|=b.bass.velocity!=0;harmony|=b.harmony[0].velocity!=0;drum|=b.drums[0].velocity!=0;}
        }
        assert(lead && harmony && bass);
        if(style==9 || style==5 || style==6 || style==7) assert(drum);
        aj_transport(0,9999);aj_init();assert(aj_import(notes,2));uint8_t copy[8][4]={};
        assert(aj_export(copy)==2 && !memcmp(copy,notes,8));
    }
}

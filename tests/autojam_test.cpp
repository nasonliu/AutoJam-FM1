#include "../firmware/autojam/engine.h"
#include <cassert>
#include <cstring>
#include <cstdio>

// Compare what the public sequencer actually plays over a complete arrangement.
static void checkArrangements(){
    using Mask=unsigned short;
    assert(aj_progression_count()==6);
    for(int style=0;style<14;style++){
        for(int scale=0;scale<=10;scale++){
            char progressions[6][48]={};
            for(int p=0;p<6;p++){
                aj_init();aj_config(style,12,scale,p,1,100);aj_transport(1,0);
                Mask sections[4][5]={};
                for(int bar=0;bar<16;bar++){
                    aj_bar();assert(aj_current_progression()==p);
                    if(!bar){
                        aj_progression(progressions[p]);assert(progressions[p][0]);
                        for(int prev=0;prev<p;prev++)assert(strcmp(progressions[prev],progressions[p]));
                    }
                    for(int step=0;step<16;step++){
                        aj_beat b;aj_step(step,&b);
                        if(bar%4==0){
                            bool hit[]={bool(b.drums[0].velocity),bool(b.drums[1].velocity),bool(b.drums[2].velocity),bool(b.bass.velocity),bool(b.harmony[0].velocity)};
                            for(int lane=0;lane<5;lane++)if(hit[lane])sections[bar/4][lane]|=1u<<step;
                        }
                    }
                }
                for(int i=0;i<4;i++)for(int j=0;j<i;j++)assert(memcmp(sections[i],sections[j],sizeof sections[i]));
            }
        }
    }
}
static void checkVariationThresholds(){
    const int variations[]={0,1,33,34,66,67,100};
    unsigned short reference[4][5]={};
    for(int v:variations){
        aj_init();aj_config(5,12,0,0,1,v);aj_transport(1,0);
        for(int bar=0;bar<16;bar++){
            aj_bar();
            if(bar%4)continue;
            int section=bar/4;unsigned short masks[5]={};
            for(int step=0;step<16;step++){
                aj_beat b;aj_step(step,&b);
                bool hit[]={bool(b.drums[0].velocity),bool(b.drums[1].velocity),bool(b.drums[2].velocity),bool(b.bass.velocity),bool(b.harmony[0].velocity)};
                for(int lane=0;lane<5;lane++)if(hit[lane])masks[lane]|=1u<<step;
            }
            if(!v)memcpy(reference[section],masks,sizeof masks);
            bool changed=memcmp(reference[section],masks,sizeof masks)!=0;
            assert(changed==(section>0 && v>=1+(section-1)*33));
        }
    }
}
int main() {
    checkArrangements();
    checkVariationThresholds();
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

#include "../firmware/autojam/engine.h"
#include "../firmware/autojam/Jam.h"
#include <initializer_list>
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
// Exercise the public bar/beat path with one- and two-bar player motifs.
static void checkMotifChains(){
    using namespace groove;
    const uint8_t motif[8][4]={{0,60,96,5},{3,62,78,7},{7,64,84,8},
        {10,67,90,4},{14,65,80,4},{18,67,86,8},{24,69,88,8},{29,67,82,6}};
    unsigned rhythms[8]={};
    for(unsigned count: {1u,5u,8u}){
        for(int mode=0;mode<2;++mode)for(unsigned seed=1;seed<=32;++seed){
            Jam jam;jam.seed(seed);jam.setMode(mode!=0);jam.setStyle(Pop);
            if(!mode) jam.selectChord(CMaj7);
            assert(jam.importMotif(motif,count));jam.start();
            for(int bar=0;bar<8;++bar){
                jam.beginBar();unsigned mask=0;int last=-1;
                for(int step=0;step<16;++step){
                    auto h=jam.beat(step).lead;
                    if(!h.velocity)continue;
                    assert(h.note>=59 && h.note<=84 && h.gate);
                    mask|=1u<<step;last=h.note;
                    if(bar>1)assert(step*4+h.gate<=64);
                }
                if(bar==0 || (count==8 && bar==1)){
                    unsigned expected=0;
                    for(unsigned i=0;i<count;++i)if(motif[i][0]/16==bar)expected|=1u<<(motif[i][0]%16);
                    assert(mask==expected);
                }
                if(bar%4==3){assert(last>=0);assert(jamChord(jam.status().chord).contains(last));}
                if(count==5 && mode && bar==2)rhythms[seed%8]|=mask;
            }
            uint8_t saved[8][4];assert(jam.exportMotif(saved)==count && !memcmp(saved,motif,count*4));
        }
    }
    unsigned combined=0;for(unsigned mask:rhythms)combined|=mask;
    assert(combined & (1u<<1 | 1u<<6 | 1u<<9));
}
static void checkConsonantReplies(){
    using namespace groove;
    const uint8_t input[8][4]={{0,60,96,5},{3,61,78,7},{7,67,84,8},{12,73,90,4}};
    for(int style=0;style<jamStyleCount;++style)for(int prog=0;prog<6;++prog){
        Jam jam;jam.setStyle(style);jam.setProgression(prog);jam.seed(71);
        assert(jam.importMotif(input,4));jam.start();
        int doubled=0, previousLast=-1, previousRoot=-1;
        for(int bar=0;bar<16;++bar){
            jam.beginBar();const auto& chord=jamChord(jam.status().chord);
            int last=-1;
            for(int s=0;s<16;++s){
                auto b=jam.beat(s);if(!b.lead.velocity) continue;
                if(bar){
                    assert(chord.contains(b.lead.note));
                    for(auto h:b.leadChord)if(h.velocity){
                        int d=(b.lead.note-h.note+120)%12;
                        assert(d==0 || d==3 || d==4 || d==5 || d==7 || d==8 || d==9);
                        if(h.note<b.lead.note && h.gate==b.lead.gate) ++doubled;
                    }
                    if(last<0 && bar%4==0 && previousRoot>=0){
                        assert(b.lead.note%12==chord.root);
                        if((chord.root-previousRoot+12)%12==5 && previousLast%12==(previousRoot+4)%12)
                            assert((b.lead.note-previousLast+24)%12==1);
                    }
                }
                last=b.lead.note;
            }
            assert(last>=0);previousLast=last;previousRoot=chord.root;
        }
        assert(doubled>0);
    }
}
int main() {
    checkConsonantReplies();
    checkMotifChains();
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

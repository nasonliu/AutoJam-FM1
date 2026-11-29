// SPDX-License-Identifier: GPL-3.0-only
#include "engine.h"
#include "Jam.cpp"
using namespace groove;
inline void *operator new(size_t, void *p) noexcept { return p; }
alignas(Jam) static uint8_t storage[sizeof(Jam)];
static Jam *engine;
void aj_init(void) { engine = new(storage) Jam(); }
void aj_transport(int play,uint32_t now) { if(play) engine->start(); else engine->stop(now); }
void aj_record(uint32_t now) { engine->toggleCapture(now); }
void aj_key(int n,int tag,int on,uint32_t now,int cell,int step) {
    const auto &s=engine->status();
    int pitch=n-jamPitch(s,0);
    if(on && s.capturing) engine->capture(pitch,104,now,cell,tag);
    else if(!on && s.capturing) engine->releaseCapture(tag,now);
    else if(!s.automatic && s.active) {
        if(on) engine->captureLoop(pitch,104,step,tag);
        else engine->releaseLoop(tag,step);
    }
}
void aj_config(int style,int key,int scale,int prog,int automatic,int variation) {
    auto &s=engine->status();
    if(style!=(s.pendingStyle>=0?s.pendingStyle:s.style)) engine->setStyle(style);
    if(key!=(s.pendingKey>=0?s.pendingKey:s.key)) engine->setKey(key);
    if(scale!=(s.pendingScale>=0?s.pendingScale:s.scale)) engine->setScale(scale);
    if(prog!=(s.pendingProgression>=0?s.pendingProgression:s.progression)) engine->setProgression(prog);
    engine->setMode(automatic); engine->variation=variation;
}
void aj_choose(int slot) {engine->selectChord(jamChordMap(engine->status()).chord[slot]);}
void aj_drum(int d,int s) {engine->tapDrum(d,s);}
void aj_bar(void){engine->beginBar();}
void aj_step(int step,aj_beat *out){
    auto beat=engine->beat(step);
    static_assert(sizeof beat==sizeof *out,"hit layout");
    memcpy(out,&beat,sizeof beat);
}
const char *aj_style(int s){return jamStyleName(s);}
void aj_names(char *c,char *n,char *scale) {
    auto &s=engine->status();
    jamFormatChord(s,s.chord,c,20); n[0]=0;
    if(s.pendingChord>=0) jamFormatChord(s,s.pendingChord,n,20);
    jamFormatScale(s,scale,24);
}
void aj_palette(int i,char *name){auto &s=engine->status();jamFormatChord(s,jamChordMap(s).chord[i],name,20);}
int aj_cell_key(int n){auto &s=engine->status();return jamScaleTone(s.style,s.chord,n-jamPitch(s,0),s.scale);}

unsigned Jam::exportMotif(uint8_t out[8][4]) const {
    unsigned count=status_.userMotif?status_.motifNotes:0;
    for(unsigned i=0;i<count;i++) {
        const auto &e=motif_[i];out[i][0]=e.step;out[i][1]=e.note;out[i][2]=e.velocity;out[i][3]=e.gate;
    }
    return count;
}
bool Jam::importMotif(const uint8_t in[8][4],unsigned count) {
    if(count>8)return false;
    for(unsigned i=0;i<count;i++)if(in[i][0]>=32 || in[i][1]>127 || in[i][2]>127 || !in[i][2])return false;
    for(unsigned i=0;i<count;i++)motif_[i]={in[i][0],in[i][1],in[i][2],in[i][3]};
    status_.userMotif=count!=0; status_.motifNotes=count; newMotif_=true; return true;
}
unsigned aj_export(uint8_t out[8][4]){return engine->exportMotif(out);}
int aj_import(const uint8_t in[8][4],unsigned count){return engine->importMotif(in,count);}

int aj_current_progression(void){return engine->status().progression;}
int aj_progression_count(void){return jamProgressionCount;}
int aj_current_style(void){return engine->status().style;}
int aj_root(void){return jamKey(engine->status());}
int aj_loop_input(void){return engine->status().loopInput;}
void aj_progression(char *name){jamFormatProgression(engine->status(),name,48);}

int Jam::circleChords(char labels[4][20],int& slot,int& root) const {
    root=(jamPitch(status_,jamChord(status_.chord).root)+12)%12;
    slot=0;
    if(!status_.automatic){
        jamFormatChord(status_,status_.chord,labels[0],20);
        if(status_.pendingChord<0)return 1;
        jamFormatChord(status_,status_.pendingChord,labels[1],20);return 2;
    }
    const auto& p=progressionFor(status_.style,status_.scale,status_.progression);
    int cycle=p.length*p.barsPerChord;
    int i=(status_.active && !firstBar_)?((position_+cycle-1)%cycle)/p.barsPerChord:0;
    int start=i/4*4;slot=i-start;
    int n=p.length-start;if(n>4)n=4;
    for(int j=0;j<n;++j)jamFormatChord(status_,p.chords[start+j],labels[j],20);
    if(!status_.active)root=(jamPitch(status_,jamChord(p.chords[0]).root)+12)%12;
    else jamFormatChord(status_,status_.chord,labels[slot],20);
    return n;
}
int aj_circle(char labels[4][20],int* slot,int* root){return engine->circleChords(labels,*slot,*root);}

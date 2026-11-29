// SPDX-License-Identifier: GPL-3.0-only
#include "moon_art.inc"
enum { MO_BG=0x20e7, MO_TILE=0x4190, MO_GRID=0x728f, MO_GOLD=0xfe6c,
       MO_PINK=0xfc97, MO_WHITE=0xffba, MO_MINT=0x9f3a };
static const char *const moon_names[]={"C","Db","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
static struct {
    char chords[4][20];int slot,root,n,from,jump,bob;
    uint16_t manual,autoNotes;uint8_t path[6],count;
} moon;
static uint32_t moon_frames;
static int moon_x(int vertex,int radius){return 119+moon_unit[vertex%48][0]*radius/100;}
static int moon_y(int vertex,int radius){return 106+moon_unit[vertex%48][1]*radius/100;}
static int moon_vertex(int pc){return 4*(pc*7%12);}
static void moon_sample(uint32_t now){
    static int previous=-1;
    static uint32_t changed;
    moon.n=aj_circle(moon.chords,&moon.slot,&moon.root);
    if(moon.root!=previous){
        moon.from=previous<0?moon.root:previous;previous=moon.root;changed=now;
    }
    moon.jump=now-changed<300?(int)(now-changed):300;
    moon.bob=playing?3-clamp((int)(now-beat_start)*4/(cell_ms?cell_ms:1),0,3):0;
    moon.manual=moon.autoNotes=0;
    for(int k=0;k<27;k++)if(keys_down[k])moon.manual|=1u<<(keys_down[k]%12);
    if(!trk[LEAD].p[P_MUTE]){
        for(int i=0;i<GATE_COUNT;i++)if(gates[i].track==LEAD && gates[i].end)
            moon.autoNotes|=1u<<(gates[i].pitch%12);
    }
    moon.count=moon_count;
    for(int i=0;i<moon_count;i++)moon.path[i]=moon_path[i];
}
static void moon_star(int x,int y,int r,uint16_t c){
    cv_rect(x-r,y,2*r+1,1,c);cv_rect(x,y-r,1,2*r+1,c);cv_rect(x-1,y-1,3,3,c);
}
static void moon_center(int x,int y,const aafont_t* f,const char* s,uint16_t fg,uint16_t bg){
    cv_text_on(x-text_w(f,s)/2,y,f,s,fg,bg);
}
static void moon_draw(int bottom){
    cv_begin(240,120,MO_BG);cv_oy=bottom?-120:0;
    if(!bottom){
        cv_rrect(6,3,228,18,-5,MO_TILE,MO_BG);moon_star(15,12,4,MO_GOLD);
        cv_text_on(25,4,&AF_S,"MOON JAM",MO_WHITE,MO_TILE);
        char bpm[8];fmt_int(bpm,knobs.tempo);
        cv_text_on(118,4,&AF_S,aj_style(aj_current_style()),MO_MINT,MO_TILE);
        cv_text_on(186,4,&AF_S,bpm,MO_MINT,MO_TILE);
        cv_text_on(209,4,&AF_S,"BPM",MO_MINT,MO_TILE);
    }
    for(int r=55;r<=78;r+=23)for(int i=0;i<48;i++){
        int y=moon_y(i,r),z=moon_y(i+1,r);
        if(bottom?(y<119 && z<119):(y>120 && z>120))continue;
        cv_line(moon_x(i,r),y,moon_x(i+1,r),z,MO_GRID);
    }
    moon_star(21,40,3,MO_GRID);moon_star(216,157,4,MO_GRID);
    int dest=moon_vertex(moon.root),from=moon_vertex(moon.from);
    if(moon.jump<300){
        int x=moon_x(from,68),y=moon_y(from,68);
        int ex=x+(moon_x(dest,68)-x)*moon.jump/300,ey=y+(moon_y(dest,68)-y)*moon.jump/300;
        cv_line(x,y,ex,ey,MO_GOLD);moon_star(ex,ey,4,MO_GOLD);
    }
    for(int i=1;i<moon.count;i++){
        int a=moon_vertex(moon.path[i-1]),b=moon_vertex(moon.path[i]);
        cv_line(moon_x(a,55),moon_y(a,55),moon_x(b,55),moon_y(b,55),i+1==moon.count?MO_PINK:MO_GRID);
    }
    uint16_t notes=moon.manual|moon.autoNotes;
    for(int pc=0;pc<12;pc++){
        int i=moon_vertex(pc),x=moon_x(i,78),y=moon_y(i,78);uint16_t tile=pc==moon.root?MO_GOLD:MO_TILE;
        if(bottom?y>=112:y<128){
            cv_rrect(x-12,y-8,24,17,-4,tile,MO_BG);
            moon_center(x,y-7,&AF_S,moon_names[pc],pc==moon.root?MO_BG:MO_WHITE,tile);
        }
        if(notes&(1u<<pc)){
            x=moon_x(i,55);y=moon_y(i,55);cv_rrect(x-4,y-4,9,9,-4,MO_PINK,MO_BG);cv_rect(x-1,y-1,3,3,MO_WHITE);
        }
    }
    static const uint16_t colors[]={MO_BG,MO_WHITE,MO_PINK,MO_BG,MO_MINT};
    for(unsigned i=0;i<NELEM(bunny_spans);i++){
        const uint8_t *s=bunny_spans[i];cv_rect(94+s[0],72+s[1]-moon.bob,s[2],1,colors[s[3]]);
    }
    if(bottom){
        moon_center(119,123,&AF_M,moon.chords[moon.slot],MO_GOLD,MO_BG);
        int x=cv_text(9,188,&AF_S,moon.manual?"YOU":"LEAD",MO_PINK)+5;
        for(int pc=0;pc<12;pc++)if(notes&(1u<<pc))x=cv_text(x,188,&AF_S,moon_names[pc],MO_WHITE)+3;
        if(!notes)cv_text(x,188,&AF_S,"-",MO_GRID);
        for(int j=0;j<moon.n;j++){
            int left=6+58*j;uint16_t bg=j==moon.slot?MO_GOLD:MO_TILE;
            cv_rrect(left,208,54,24,-6,bg,MO_BG);
            const char *s=moon.chords[j];
            moon_center(left+27,210,text_w(&AF_M,s)<=52?&AF_M:&AF_S,s,j==moon.slot?MO_BG:MO_WHITE,bg);
        }
        ++moon_frames;
    }
    cv_oy=0;cv_blit(0,bottom?120:0);
}
// Report the last displayed snapshot. An optional page index selects a view.
static void moon_report(const uint8_t *a,unsigned n){
    if(n && a[0]<VIEW_COUNT){stage=a[0];config_page=0;}
    ed_b(stage);ed_b(moon_frames);ed_b(moon_frames>>7);ed_b(moon.root);ed_b(moon.slot);
    ed_b(moon.manual);ed_b(moon.manual>>7);ed_b(moon.autoNotes);ed_b(moon.autoNotes>>7);
}

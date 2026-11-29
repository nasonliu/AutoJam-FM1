// SPDX-License-Identifier: GPL-3.0-only
// Host panel/DSP render: STYLE [-1=mix or solo 0..3] WAV [frame directory].
#define UI_TEST_NO_MAIN
#define gates host_gate_count
#include "ui_test.c"
#undef gates
#define irq_save() 0u
#define irq_restore(flags) ((void)(flags))
#ifndef st_load
#define st_load(id,data,len) (-1)
#define st_save(id,data,len) (-1)
#define flash_ok 0
#endif
#define jam_display_ready(elapsed) 1
#define ed_b(x) ((void)(x))
#include "../firmware/autojam/panel.inc"

static void snapshot(const char *dir,int index){
    char path[512];snprintf(path,sizeof path,"%s/%03d.ppm",dir,index);
    FILE *f=fopen(path,"wb");if(!f)exit(2);
    fprintf(f,"P6\n240 240\n255\n");
    for(int i=0;i<240*240;i++){
        uint16_t c=swap16(host_screen[i]);
        fputc((c>>11)*255/31,f);fputc((c>>5&63)*255/63,f);fputc((c&31)*255/31,f);
    }
    fclose(f);
}
#ifndef AUTOJAM_NO_RENDER_MAIN
int main(int argc,char **argv){
    if(argc<4)return 2;
    int style=atoi(argv[1]),solo=atoi(argv[2]);
    if(style<0 || style>=(int)NELEM(band_styles) || solo < -1 || solo>3)return 2;
    host_tracks_init();panel_init();jam_boot();knobs.style=style;config_apply();apply_band();
    FILE *w=fopen(argv[3],"wb");if(!w)return 2;
    unsigned frames=FS*(getenv("MOTIF")?10:6)/CTL*CTL;wav_hdr(w,frames);
    int32_t out[2*CTL];int shot=0;
    stage=VIEW_STAGE;transport(0);
    for(unsigned start=0;start<frames;start+=CTL){
        fm1_ms=(uint64_t)start*1000/FS;
        for(int t=0;t<4;t++)trk[t].p[P_MUTE]=(solo>=0 && t!=solo);
        if(getenv("MOTIF")){
            stage=VIEW_PHRASE;
            jam_remote_rec=(start==0 || (fm1_ms>=2400 && old_buttons==0 && !finishing && recording && fm1_ms<2410));
            jam_remote_keys=fm1_ms>=310 && fm1_ms<750?1u<<7:
                fm1_ms>=900 && fm1_ms<1100?1u<<11:fm1_ms>=1350 && fm1_ms<2130?1u<<14:0;
        }
        jam_poll();mix_block(out,CTL);
        for(int j=0;j<CTL;j++)wav_put(w,out[j*2],out[j*2+1]);
        if(argc>4 && fm1_ms>=100u*(shot+1)){
            jam_draw();snapshot(argv[4],shot++);
        }
    }
    return fclose(w)!=0;
}
#endif

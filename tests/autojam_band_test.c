// SPDX-License-Identifier: GPL-3.0-only
// Build with the same host flags and engine.o as autojam_render.c.
#include <assert.h>
#include <string.h>
static unsigned char slot[1024];
static int stored;
static int read_slot(void *out,int len){
    if(!stored || len<stored)return -1;
    memcpy(out,slot,stored);return stored;
}
static int write_slot(const void *data,int len){
    assert(len<=(int)sizeof slot);memcpy(slot,data,len);stored=len;return 0;
}
#define st_load(id,data,len) read_slot(data,len)
#define st_save(id,data,len) write_slot(data,len)
#define flash_ok 1
#define AUTOJAM_NO_RENDER_MAIN
#include "autojam_render.c"
#undef main
static int peak_after(int track,int note){
    int32_t out[CTL*2]; int peak=0;
    // Clear the previous voice, its release and the effect returns before measuring the new patch.
    memset(trk[track].v,0,sizeof trk[track].v);
    trk[track].p[P_DIST]=trk[track].p[P_CHOR]=trk[track].p[P_DLY]=trk[track].p[P_REV]=0;
    for(int j=0;j<12;j++)mix_block(out,CTL);
    sound(track,note,112);
    for(int j=0;j<800;j++){
        mix_block(out,CTL);
        for(int k=0;k<2*CTL;k++)if(abs(out[k])>peak)peak=abs(out[k]);
    }
    sound(track,note,0);
    return peak;
}
static void check_lead_chords(void){
    const uint8_t motif[8][4]={{0,60,96,8},{3,62,88,7},{7,64,96,8},{10,67,90,6},{14,65,83,5}};
    knobs.style=9;config_apply();apply_band();
    assert(trk[LEAD].p[P_VOICE]==V_POLY && aj_import(motif,5));
    for(int t=0;t<4;t++)trk[t].p[P_MUTE]=t!=LEAD;
    transport(fm1_ms);
    int largest=0;
    for(int cell=0;cell<128;cell++){
        fm1_ms=next_ms;jam_poll();
        if(!gates[FIRST_LEAD_CHORD].end)continue;
        int sounding=0;
        for(int k=0;k<NVOICE;k++){
            const voice_t* v=&trk[LEAD].v[k];
            if(v->active && v->gate)sounding++;
        }
        if(sounding>largest)largest=sounding;
        assert(gates[0].end && gates[FIRST_LEAD_CHORD].track==LEAD);
        assert(gates[0].pitch!=gates[FIRST_LEAD_CHORD].pitch);
    }
    assert(largest>=3);
    transport(fm1_ms);
    for(int i=0;i<GATE_COUNT;i++)assert(!gates[i].end);
    aj_init();jam_boot();
}
static void check_moon_page(void){
    stage=VIEW_PHRASE;
    for(int i=0;i<4;i++){
        fm1_in.buttons=1u<<panel.btn[B_HOME];jam_poll();
        fm1_in.buttons=0;jam_poll();
    }
    assert(stage==VIEW_MOON);
    for(int k=7;k<=14;k+=(k==7?4:3))key_event(k,1,fm1_ms,0);
    moon_sample(fm1_ms);
    assert(moon.manual==((1<<0)|(1<<4)|(1<<7)));
    for(int k=7;k<=14;k+=(k==7?4:3))key_event(k,0,fm1_ms,0);
    moon_sample(fm1_ms);assert(!moon.manual);
    knobs.style=9;knobs.key=2;config_apply();apply_band();transport(fm1_ms);
    const int roots[]={2,9,11,7};
    for(int bar=0;bar<4;bar++)for(int tick=0;tick<16;tick++){
        fm1_ms=next_ms;jam_poll();moon_sample(fm1_ms);
        assert(moon.root==roots[bar] && moon.slot==bar);
    }
    transport(fm1_ms);knobs.key=12;config_apply();stage=VIEW_PHRASE;
}
int main(void){
    host_tracks_init();panel_init();jam_boot();check_lead_chords();check_moon_page();
    // Exercise the physical encoder across the old end of the list.
    knobs.style=13;config_apply();apply_band();
    for(int style=14;style<=16;style++){
        host_enc[panel.enc[EN_ALGO]]=panel.dir[EN_ALGO];jam_poll();
        assert(knobs.style==style && applied_style==style);
    }
    trk[KIT].p[P_MUTE]=0;
    for(int slice=0;slice<8;slice++) assert(peak_after(KIT,96+slice)>50);
    host_enc[panel.enc[EN_ALGO]]=panel.dir[EN_ALGO];jam_poll();assert(applied_style==0);
    // The acid line needs a held source note to glide into the target.
    knobs.style=14;config_apply();apply_band();transport(fm1_ms);
    trk[BASS].p[P_MUTE]=0;
    for(int b=0;b<32;b++){int32_t samples[CTL*2];mix_block(samples,CTL);}
    int ties=0,accents=0,ordinary=0;
    for(int cell=0;cell<64;cell++){
        fm1_ms=next_ms;jam_poll();
        aj_beat beat;aj_step(step,&beat);
        if(!beat.bass.velocity)continue;
        if(beat.slide && trk[BASS].v[0].gstep>0)ties++;
        if(trk[BASS].p[P_ED_FLT]==60)accents++;
        if(trk[BASS].p[P_ED_FLT]==35)ordinary++;
        int32_t samples[CTL*2];mix_block(samples,CTL);
    }
    assert(ties && accents && ordinary);
    transport(fm1_ms);
    for(int t=0;t<4;t++)trk[t].p[P_MUTE]=t!=LEAD;
    // Over four bars the integer scheduler must retain the tempo at both swing rates
    // and every panel BPM. The DSP delay uses that same quarter-note clock.
    for(int s=0;s<(int)NELEM(band_styles);s++){
        knobs.style=s;config_apply();apply_band();
        for(int bpm=40;bpm<=220;bpm++){
            knobs.tempo=bpm;config_apply();
            assert(song.g[G_BPM]==bpm);
            transport(fm1_ms);
            uint32_t start=fm1_ms;
            for(int cell=0;cell<64;cell++){
                fm1_ms=next_ms;
                jam_poll();
                assert(step==(cell&15));
            }
            assert(next_ms-start==960000u/bpm);
            transport(fm1_ms);
        }
    }
    knobs.tempo=110;knobs.style=9;config_apply();apply_band();
    int sounds=sound_count();
    for(int i=1;i<=sounds;i++){
        choices[applied_style][LEAD]=i;set_track(LEAD);
        if(peak_after(LEAD,60)<5){fprintf(stderr,"silent patch %d %s\n",i,track_name(LEAD));return 1;}
    }
    for(int t=0;t<4;t++)trk[t].p[P_MUTE]=t!=KIT;
    for(int i=1;i<=KIT_CHOICES;i++){
        choices[applied_style][KIT]=i;set_track(KIT);
        for(int j=0;j<16;j++)if(peak_after(KIT,pad_note[j])<5){
            fprintf(stderr,"silent kit %d %s note %d\n",i,track_name(KIT),pad_note[j]);return 1;
        }
    }
    for(int s=0;s<14;s++){
        knobs.style=s;config_apply();apply_band();
        for(int t=0;t<4;t++){
            choices[s][t]=0;set_track(t);
            assert(t==KIT?trk[t].p[P_E0]==band_styles[s].kit:track_patch[t].engine==band_styles[s].sounds[t].engine);
            select_sound(t,1+s+t);
        }
    }
    // Route actual panel encoder detents, independent of the four mix knobs.
    stage=VIEW_TRACKS; selected_track=LEAD;
    host_enc[panel.enc[EN_SELECT]]=panel.dir[EN_SELECT];
    host_enc[panel.enc[EN_PRESET]]=panel.dir[EN_PRESET];
    jam_poll();
    assert(selected_track==BASS && choices[13][BASS]==16 && choices[13][LEAD]==14);
    host_enc[panel.enc[EN_PRESET]]=-panel.dir[EN_PRESET];jam_poll();
    save_session();assert(stored==sizeof(struct track_session));memset(choices,0,sizeof choices);jam_boot();
    for(int s=0;s<14;s++)for(int t=0;t<4;t++)assert(choices[s][t]==1+s+t);
    stage=VIEW_PHRASE;knobs.progression=0;
    host_enc[panel.enc[EN_SELECT]]=-panel.dir[EN_SELECT];jam_poll();
    assert(knobs.progression==5 && aj_current_progression()==5);
    save_session();knobs.progression=0;jam_boot();assert(knobs.progression==5);
    fm1_in.buttons=1u<<panel.btn[B_ARP];jam_poll();
    assert(knobs.progression==0);fm1_in.buttons=0;jam_poll();
    struct band_session legacy={0};legacy.motif.magic=0x314d4a41;legacy.motif.controls=knobs;
    legacy.motif.controls.style=4;legacy.motif.controls.tone=9;legacy.rhythm_data=rhythm;legacy.rhythm_data.kit=3;
    write_slot(&legacy,sizeof legacy);memset(choices,0,sizeof choices);jam_boot();
    assert(choices[4][LEAD]==9 && choices[4][KIT]==3 && choices[4][BASS]==0);
    struct track_session previous={0};
    previous.band=legacy;
    previous.sounds[13][BASS]=29;
    write_slot(&previous,OLD_TRACK_SESSION);memset(choices,0,sizeof choices);jam_boot();
    assert(choices[13][BASS]==29 && choices[14][BASS]==0);
    knobs.style=16;config_apply();apply_band();choices[16][KIT]=KIT_CHOICES;
    save_session();memset(choices,0,sizeof choices);jam_boot();
    assert(knobs.style==16 && choices[16][KIT]==KIT_CHOICES && choices[13][BASS]==29);
    printf("%d melodic sounds, %d kits, 17 styles, slice and legacy save tests passed\n",sounds,KIT_CHOICES);
    return 0;
}

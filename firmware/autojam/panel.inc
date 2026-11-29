// SPDX-License-Identifier: GPL-3.0-only
// The main loop owns the phrase engine and panel. Only the audio ISR touches voices.
#include "engine.h"
enum { LEAD, BASS, CHORD, KIT };
#include "band.inc"
static struct {
    int tempo,variation,density,level,style,key,scale,progression,oct,tone,automatic,smart;
} knobs={110,100,100,94,9,12,0,0,0,0,1,0};
static struct { uint8_t pitch,start,length,tag; } bars[2][48];
static uint8_t count[2], stage,playing,recording,finishing,waiting,step,config_page;
static uint8_t keys_down[27], lead_note;
static uint32_t old_buttons,old_keys,next_ms,cell_ms,last_step,record_start,record_cell;
static uint32_t flash_at[4],notice_until;
static char notice[34];
static int touched_knob=-1;
static uint32_t knob_until;
static uint32_t rand_state=210731;
static void tell(const char *s){str_cpy(notice,s,sizeof notice);notice_until=fm1_ms+1300;}
static void config_apply(void){song.g[G_BPM]=knobs.tempo;aj_config(knobs.style,knobs.key,knobs.scale,knobs.progression,knobs.automatic,knobs.variation);}
static int button(uint32_t mask,int b){return (mask >> panel.btn[b]) & 1;}
enum {VIEW_PHRASE,VIEW_STAGE,VIEW_TRACKS,VIEW_DRUMS,VIEW_MOON,VIEW_COUNT};
static struct {
    uint16_t pattern[4][16];
    uint8_t bank, pad, kit, tune, decay, bass, chord, drums;
} rhythm={.tune=64,.decay=64,.bass=102,.chord=92,.drums=111};
static int applied_style=-1,pending_bank=-1;
static uint8_t drum_page_edit;
static uint16_t timeline[6],bar_number;
static uint32_t pad_time[16],step_duration,beat_start;
static uint8_t choices[NELEM(band_styles)][4], selected_track;
static band_sound track_patch[3];
static void apply_mix(void){
    // Balance the plucked/string patches against the sustained bass presets.
    static const uint8_t lead_trim[]={0,2,6,16,14,0,0,0,0,0,12,21,6,0,0,0,0};
    int style=aj_current_style();
    trk[LEAD].p[P_LEVEL]=knobs.level?clamp(knobs.level+(choices[style][LEAD]?0:lead_trim[style]),1,127):0;
    trk[BASS].p[P_LEVEL]=rhythm.bass;
    trk[CHORD].p[P_LEVEL]=rhythm.chord?clamp(rhythm.chord+(style==4?16:0),1,127):0;trk[KIT].p[P_LEVEL]=rhythm.drums;
}
static void apply_kit(void){
    trk[KIT].p[P_E0]=choices[applied_style][KIT]?kit_code(choices[applied_style][KIT]):band_styles[applied_style].kit;
    trk[KIT].p[P_E1]=rhythm.tune; trk[KIT].p[P_E3]=rhythm.decay;
}
static const char *track_name(int t){
    if(t==KIT)return N_DRUM_KIT[trk[KIT].p[P_E0]];
    band_sound p=track_patch[t];
    return p.patch<128?ENGINES[p.engine]->presets[p.patch].name:sloop_sounds[p.patch-128].preset.name;
}
static void set_track(int t){
    if(t==KIT){apply_kit();return;}
    track_patch[t]=sound_choice(choices[applied_style][t],band_styles[applied_style].sounds[t]);
    load_sound(t,track_patch[t]);
    if(t==CHORD || t==LEAD)trk[t].p[P_VOICE]=V_POLY;
    if(!choices[applied_style][t] && t==CHORD && (applied_style==1 || applied_style==3))
        trk[t].p[P_REL]=clamp(trk[t].p[P_REL],0,25);
    if(t==BASS && applied_style<14 && track_patch[t].engine==12 && !choices[applied_style][BASS]){
        // Preserve the order of the original fourteen FM bass modulation depths.
        static const int8_t depth[]={4,-5,-9,-4,-2,4,12,7,14,-1,-4,-11,-2,1};
        trk[t].p[P_E2]=depth[applied_style];
    }
    apply_mix();
}
static void select_sound(int track,int delta){
    uint8_t *v=&choices[applied_style][track];
    *v=clamp(*v+delta,0,track==KIT?KIT_CHOICES:sound_count());
    set_track(track);
    tell(*v?track_name(track):"STYLE DEFAULT");
}
static void apply_band(void){
    applied_style=aj_current_style();
    for(int t=0;t<4;t++)set_track(t);
}
static void sound(int track,int pitch,int vel) {
    // Between blocks, masking the audio IRQ bounds a single voice update.
    uint32_t flags=irq_save();
    if(vel) trk_note_on(&trk[track],pitch,vel);
    else trk_note_off(&trk[track],pitch);
    irq_restore(flags);
    if(vel) flash_at[track]=fm1_ms;
}
static void play_drum(int note,int velocity,int lane,uint32_t now){
    sound(KIT,note,velocity);
    timeline[lane]|=1u<<step;
    for(unsigned i=0;i<NELEM(pad_note);i++)if(pad_note[i]==note)pad_time[i]=now;
}
static unsigned clock_remainder;
// Measured after dispatch of the full step. The host reads after playback.
static uint32_t timed_steps, latest_dispatch, late_steps;
static unsigned weight(int cell){
    int swing=knobs.automatic?band_styles[applied_style].swing:0;
    return 100+(cell%4<2?swing:-swing);
}
static unsigned duration(int cell,unsigned base){
    return (base*weight(cell)+50)/100;
}
enum { FIRST_LEAD_CHORD=5, GATE_COUNT=7 };
static struct {uint8_t pitch,track;uint32_t end;} gates[GATE_COUNT];
static void release_lane(int lane) {
    if(!gates[lane].end) return;
    sound(gates[lane].track,gates[lane].pitch,0);
    gates[lane].end=0;
    if(!lane) lead_note=0;
}
static void release_lead(void){
    release_lane(0);
    for(int lane=FIRST_LEAD_CHORD;lane<GATE_COUNT;++lane)release_lane(lane);
}
static void hit(int lane,int track,aj_hit h,uint32_t now) {
    if(!h.velocity) return;
    release_lane(lane);
    sound(track,h.note,h.velocity);
    gates[lane].track=track; gates[lane].pitch=h.note;
    unsigned span=0;
    for(int units=h.gate?h.gate:4,cell=step;units>0;units-=4,cell++)
        span+=duration(cell,cell_ms)*(units<4?units:4);
    gates[lane].end=now+span/4;
    timeline[track==BASS?3:track==CHORD?4:5]|=1u<<step;
    if(!lane) lead_note=h.note;
}
// Only the dedicated 303 patch interprets ties. User bass patches keep their own articulation.
static void hit_bass(const aj_beat *beat,uint32_t now){
    if(applied_style!=14 || track_patch[BASS].patch!=131 || !beat->bass.velocity){
        hit(1,BASS,beat->bass,now);return;
    }
    track_t *t=&trk[BASS];
    t->p[P_VOICE]=V_LEGATO;
    t->p[P_GLIDE]=beat->slide?22:0;
    t->p[P_ED_FLT]=beat->bass.velocity>=100?60:35;
    if(beat->slide && gates[1].end && gates[1].pitch!=beat->bass.note){
        uint8_t old=gates[1].pitch;
        sound(BASS,beat->bass.note,beat->bass.velocity);
        sound(BASS,old,0);
        gates[1].pitch=beat->bass.note;
        gates[1].end=now+duration(step,cell_ms)*beat->bass.gate/4;
        timeline[3]|=1u<<step;
    }else hit(1,BASS,beat->bass,now);
}
static void trace(int row,int pitch,int pos,int len,int tag) {
    if(pos>=32 || count[row]>=NELEM(bars[row])) return;
    int i=count[row]++;
    bars[row][i].pitch=pitch;bars[row][i].start=pos;
    bars[row][i].length=clamp(len,1,32-pos);bars[row][i].tag=tag;
}
static uint8_t moon_path[6],moon_count;
static void moon_note(int midi){
    uint8_t pc=midi%12;
    if(moon_count && moon_path[moon_count-1]==pc)return;
    if(moon_count==NELEM(moon_path)){
        for(int i=1;i<moon_count;i++)moon_path[i-1]=moon_path[i];
        --moon_count;
    }
    moon_path[moon_count++]=pc;
}
static void finish_record(uint32_t now) {
    aj_record(now); recording=finishing=0; waiting=1;
}
static void transport(uint32_t now){
    moon_count=0;playing=!playing;
    if(playing)timed_steps=latest_dispatch=late_steps=0;
    aj_transport(playing,now);
    step=15;clock_remainder=0;next_ms=now;bar_number=0;
    if(!playing){
        for(int i=0;i<GATE_COUNT;i++)release_lane(i);
        recording=finishing=waiting=0;
    }
}
static int grid_step(uint32_t now) {
    return step+(playing && now-last_step>=step_duration/2);
}
static void key_event(int k,int on,uint32_t now,uint32_t buttons) {
    int slot=key_place(k);
    if(on && button(buttons,B_SCL) && !key_black(k) && slot<8){aj_choose(slot);return;}
    if(on && !key_black(k) && (button(buttons,B_FX) || (stage==VIEW_DRUMS && !config_page))){
        if(drum_page_edit && stage==VIEW_DRUMS && !button(buttons,B_FX)){
            rhythm.pattern[rhythm.bank][rhythm.pad]^=1u<<slot;
            if(!(rhythm.pattern[rhythm.bank][rhythm.pad]>>slot&1))return;
            slot=rhythm.pad;
        }
        int lane=slot==0?0:(slot==1 || slot==4 || slot==5)?1:2;
        play_drum(trk[KIT].p[P_E0]==DK_SLICE && slot>=8 ? 96+slot-8 : pad_note[slot],116,lane,now);
        pad_time[slot]=now;
        if(playing && !drum_page_edit)aj_drum(lane,grid_step(now)%16);
        return;
    }
    int n=keys_down[k];
    int was_loop_input=aj_loop_input();
    if(on){
        n=53+k+12*knobs.oct;
        if(knobs.smart && !key_black(k)) {
            int degree=slot-4; n=60+aj_root()+12*knobs.oct;
            int dir=degree<0?-1:1;
            while(degree){do {n+=dir;} while(n>0 && n<127 && !aj_cell_key(n)); degree-=dir;}
        }
        n=clamp(n,1,127);keys_down[k]=n;
        sound(LEAD,n,104);moon_note(n);
        if(recording && !finishing) {
            if(!count[0]){record_start=now;record_cell=cell_ms;}
            int pos=(now-record_start+record_cell/2)/record_cell;
            if(count[0]<8 && (!count[0] || bars[0][count[0]-1].start!=pos))
                trace(0,n,pos,1,k+1);
        }
    } else {
        if(!n)return;
        keys_down[k]=0;sound(LEAD,n,0);
        if(recording || !knobs.automatic) for(int i=0;i<count[0];i++)if(bars[0][i].tag==k+1){
            int end=(now-record_start+record_cell/2)/record_cell;
            bars[0][i].length=clamp(end-bars[0][i].start,1,32-bars[0][i].start);
            bars[0][i].tag=0;
        }
    }
    if(!finishing || !on)aj_key(n,k+1,on,now,cell_ms,grid_step(now));
    if(on && !knobs.automatic && !recording && aj_loop_input()){
        if(!was_loop_input || !count[0]){count[0]=0;record_start=now;record_cell=cell_ms;}
        trace(0,n,(now-record_start+record_cell/2)/record_cell,1,k+1);
    }
}
static void advance(uint32_t now){
    step=(step+1)%16; last_step=now;
    if(!(step&3))beat_start=next_ms;
    if(!step){
        aj_bar();if(applied_style!=aj_current_style())apply_band();
        if(pending_bank>=0){rhythm.bank=pending_bank;pending_bank=-1;}
        memset(timeline,0,sizeof timeline);count[1]=0;waiting=0;bar_number++;
    }
    // Carry fractional milliseconds into the next tick at every tempo and swing.
    unsigned denominator=100u*knobs.tempo;
    unsigned ticks=15000u*weight(step)+clock_remainder;
    step_duration=ticks/denominator;
    clock_remainder=ticks%denominator;
    const arrangement *a=&band_styles[applied_style];
    aj_beat beat; aj_step(step,&beat);
    uint8_t velocities[104]={0};
    uint8_t pitches[]={36,a->backbeat,a->cymbal};
    if(trk[KIT].p[P_E0]!=DK_SLICE || applied_style!=16)
        for(int i=0;i<3;i++)velocities[pitches[i]]=beat.drums[i].velocity;
    for(int i=0;i<16;i++)if(rhythm.pattern[rhythm.bank][i]>>step&1)velocities[trk[KIT].p[P_E0]==DK_SLICE && i>=8 ? 96+i-8 : pad_note[i]]=112;
    for(int n=35;n<104;n++)if(velocities[n]){
        int lane=n==36?0:(n==38 || n==39 || n==37 || n==45 || n==48)?1:2;
        play_drum(n,velocities[n],lane,now);
    }
    if(beat.slice && trk[KIT].p[P_E0]==DK_SLICE){
        int slice=beat.slice-1;
        int pad=(slice==0 || slice==4)?0:(slice==2 || slice==6)?1:2;
        play_drum(96+slice,108,pad,now);
        pad_time[pad]=now;
    }
    hit_bass(&beat,now);
    for(int i=0;i<3;i++)hit(i+2,CHORD,beat.harmony[i],now);
    rand_state=rand_state*1664525u+1013904223u;
    if(!recording && !waiting && beat.lead.velocity &&
       (!(step%4) || (int)(rand_state>>24)*100/256<knobs.density)){
        release_lead(); // Release the whole old voicing before retriggering common tones.
        hit(0,LEAD,beat.lead,now);moon_note(beat.lead.note);trace(1,beat.lead.note,step,(beat.lead.gate+3)/4,0);
        for(int i=0;i<2;i++){
            aj_hit h=beat.leadChord[i];
            if(!h.velocity)continue;
            hit(FIRST_LEAD_CHORD+i,LEAD,h,now);
            trace(1,h.note,step,(h.gate+3)/4,0);
        }
    }
}
// Slot D is written only by SAVE. Existing Felucca projects require a second press.
struct jam_session {uint32_t magic; typeof(knobs) controls; uint8_t count,notes[8][4];};
struct band_session {struct jam_session motif;typeof(rhythm) rhythm_data;};
struct track_session {struct band_session band;typeof(choices) sounds;};
enum { ORIGINAL_STYLES=14, OLD_TRACK_SESSION=sizeof(struct band_session)+ORIGINAL_STYLES*4 };
static uint32_t confirm_until;
static void save_session(void){
    if(playing){tell("STOP BEFORE SAVE");return;}
    struct track_session session;
    memset(&session,0,sizeof session);
    struct band_session *saved=&session.band;
    struct jam_session data={0};
    int old=st_load(OBJ_PROJECT0+3,&session,sizeof session); data=saved->motif;
    if(project_used(3) && ((old!=(int)sizeof data && old!=(int)sizeof *saved && old!=OLD_TRACK_SESSION && old!=(int)sizeof session) || data.magic!=0x314d4a41) &&
       (int32_t)(confirm_until-fm1_ms)<=0){confirm_until=fm1_ms+2500;tell("REPLACE SLOT D? SAVE AGAIN");return;}
    data.magic=0x314d4a41;data.controls=knobs;data.count=aj_export(data.notes);
    saved->motif=data;saved->rhythm_data=rhythm;memcpy(session.sounds,choices,sizeof choices);
    tell(flash_ok && st_save(OBJ_PROJECT0+3,&session,sizeof session)==0?"SESSION SAVED":"SAVE FAILED");
}
static void jam_boot(void){
    led_pos_init();
    aj_init();
    struct track_session session;
    memset(&session,0,sizeof session);
    struct band_session *saved=&session.band;
    int size=flash_ok?st_load(OBJ_PROJECT0+3,&session,sizeof session):-1;
    struct jam_session data=saved->motif;
    if((size==sizeof data || size==sizeof *saved || size==OLD_TRACK_SESSION || size==sizeof session) && data.magic==0x314d4a41 &&
       data.controls.tempo>=40 && data.controls.tempo<=220 && data.controls.tone>=0 && data.controls.tone<=sound_count() &&
       data.controls.style>=0 && (unsigned)data.controls.style<NELEM(band_styles) && aj_import(data.notes,data.count)){
        knobs=data.controls;
        knobs.progression=clamp(knobs.progression,0,aj_progression_count()-1);
        if((size==sizeof *saved || size==OLD_TRACK_SESSION || size==sizeof session) && saved->rhythm_data.bank<4 && saved->rhythm_data.pad<16 && saved->rhythm_data.kit<=9)
            rhythm=saved->rhythm_data;
        if(size==sizeof data){static const uint8_t old_tones[]={1,13,19,24,29,43};knobs.tone=old_tones[clamp(knobs.tone,0,5)];}
        if(size==sizeof session || size==OLD_TRACK_SESSION){
            int styles=size==OLD_TRACK_SESSION?ORIGINAL_STYLES:NELEM(band_styles);
            for(int s=0;s<styles;s++)for(int t=0;t<4;t++){
                unsigned v=session.sounds[s][t];
                if(v<=(unsigned)(t==KIT?KIT_CHOICES:sound_count()))choices[s][t]=v;
            }
        }else{
            choices[knobs.style][LEAD]=knobs.tone;
            choices[knobs.style][KIT]=rhythm.kit;
        }
        for(int i=0;i<data.count;i++)trace(0,data.notes[i][1],data.notes[i][0],(data.notes[i][3]+3)/4,0);
    }
    config_apply();cell_ms=15000/knobs.tempo;
    set_engine_of(&trk[KIT],ENGI_DRUM);apply_band();
}
static void control_value(const char *label,int value){
    char buf[34];str_cpy(buf,label,sizeof buf);fmt_int(buf+str_len(buf),value);tell(buf);
}
static void jam_poll(void) {
    uint32_t now=fm1_ms,buttons=fm1_in.buttons,keys=fm1_in.notes|jam_remote_keys;
    uint32_t pressed=buttons & ~old_buttons,changed=old_keys^keys;
    old_buttons=buttons;old_keys=keys;
    uint8_t remote=jam_remote_cmd;
    if(remote){jam_remote_cmd=0;if((remote==0xfa)!=playing)transport(now);}
    if(button(pressed,B_SAVE))save_session();
    if(button(pressed,B_EDIT)){
        if(stage==VIEW_DRUMS && !config_page)drum_page_edit=!drum_page_edit;
        else {stage=config_page=0;tell("YOU / LAST MOTIF");}
    }
    if(button(pressed,B_ENV) && stage!=VIEW_DRUMS){trk[LEAD].p[P_REL]=(trk[LEAD].p[P_REL]+24)%128;control_value("LEAD RELEASE ",trk[LEAD].p[P_REL]);}
    if(button(pressed,B_LFO)){trk[LEAD].p[P_LD_PIT]=(trk[LEAD].p[P_LD_PIT]+4)%16;control_value("VIBRATO ",trk[LEAD].p[P_LD_PIT]);}
    if(button(pressed,B_PLAY))transport(now);
    if(button(pressed,B_REC) || jam_remote_rec){
        jam_remote_rec=0;
        if(stage!=VIEW_MOON)stage=VIEW_PHRASE;
        config_page=0;
        if(!playing)transport(now);
        if(recording){finishing=1;}
        else{release_lead();aj_record(now);count[0]=0;recording=1;waiting=0;}
    }
    if(button(pressed,B_HOME)){if(config_page)config_page=0;else stage=(stage+1)%VIEW_COUNT;}
    if(button(pressed,B_GLO))config_page=!config_page;
    if(button(pressed,B_SEQ) && !recording){knobs.automatic=!knobs.automatic;config_apply();}
    if(button(pressed,B_ARP)){knobs.progression=(knobs.progression+1)%aj_progression_count();config_apply();control_value("PROGRESSION P",knobs.progression+1);}
    if(button(pressed,B_OCTUP))knobs.oct=clamp(knobs.oct+1,-2,2);
    if(button(pressed,B_OCTDN))knobs.oct=clamp(knobs.oct-1,-2,2);
    int s=panel_enc(EN_ALGO);
    if(s){int n=NELEM(band_styles);knobs.style=(knobs.style+s%n+n)%n;config_apply();
        if(!playing)apply_band();tell(aj_style(knobs.style));}
    int track_view=stage==VIEW_TRACKS && !config_page;
    s=panel_enc(EN_SELECT);
    if(s && track_view)selected_track=clamp(selected_track+s,0,3);
    else if(s){int n=aj_progression_count();knobs.progression=(knobs.progression+s%n+n)%n;config_apply();control_value("PROGRESSION P",knobs.progression+1);}
    s=panel_enc(EN_PRESET);
    if(s)select_sound(track_view?selected_track:LEAD,s);
    for(int i=0;i<4;i++){
        s=panel_enc(EN_K1+i);if(!s)continue;
        touched_knob=i;knob_until=now+900;
        int *v[]={&knobs.tempo,&knobs.variation,&knobs.density,&knobs.level};
        const char *names[]={"TEMPO ","VARIATION ","DENSITY ","LEAD VOL "};
        if(!config_page && stage==VIEW_TRACKS){
            int levels[]={knobs.level,rhythm.bass,rhythm.chord,rhythm.drums};
            int value=clamp(levels[i]+s,0,127);
            if(i==LEAD)knobs.level=value;
            if(i==BASS)rhythm.bass=value;
            if(i==CHORD)rhythm.chord=value;
            if(i==KIT)rhythm.drums=value;
            apply_mix();const char *mix_names[]={"LEAD ","BASS ","CHORD ","DRUMS "};control_value(mix_names[i],value);
        }else if(!config_page && stage==VIEW_DRUMS){
            if(i==0){select_sound(KIT,s);}
            if(i==1)rhythm.pad=clamp(rhythm.pad+s,0,15);
            if(i==2){int bank=clamp((pending_bank>=0?pending_bank:rhythm.bank)+s,0,3);
                if(playing)pending_bank=bank;else rhythm.bank=bank;}
            if(i==3){uint8_t *param=button(buttons,B_ENV)?&rhythm.tune:&rhythm.decay;
                *param=clamp(*param+s,0,127);apply_kit();control_value(button(buttons,B_ENV)?"TUNE ":"DECAY ",*param);}
        }else if(config_page && i<3){
            int *options[]={&knobs.key,&knobs.scale,&knobs.smart};
            int max[]={12,10,1};*options[i]=clamp(*options[i]+s,0,max[i]);config_apply();
        }else{
            *v[i]=clamp(*v[i]+s,i?0:40,i==3?127:i?100:220);
            control_value(names[i],*v[i]);config_apply();apply_mix();
        }
    }
    cell_ms=(15000+knobs.tempo/2)/knobs.tempo;
    for(int i=0;i<GATE_COUNT;i++)if(gates[i].end && (int32_t)(now-gates[i].end)>=0)release_lane(i);
    if(playing && (int32_t)(now-next_ms)>=0){
        advance(now);
        uint32_t lag=fm1_ms-next_ms;
        if(lag>latest_dispatch)latest_dispatch=lag;
        if(lag>5)late_steps++;
        timed_steps++;
        next_ms+=step_duration;
        if((int32_t)(now-next_ms)>=0)next_ms=now+step_duration;
    }
    for(int i=0;i<27;i++)if((changed>>i)&1)key_event(i,(keys>>i)&1,now,buttons);
    if(finishing && !keys)finish_record(now);
}
#define AJ_BG 0x08c4
#define AJ_FG 0xef9d
#define AJ_YOU 0xfd47
#define AJ_BAND 0x572e
static void stage_player(int lane,uint32_t now){
    static const uint16_t colors[]={AJ_YOU,0x65de,0xba5f,AJ_BAND};
    static const char *names[]={"LEAD","BASS","CHORD","DRUM"};
    int x=8+lane*58,active=flash_at[lane] && now-flash_at[lane]<150;
    int y=18-active*3;
    uint16_t ink=colors[lane];
    cv_rect(x+12,y,12,10,ink);cv_rect(x+20,y+3,2,2,AJ_BG);
    cv_rect(x+11,y+12,14,16,ink);
    cv_rect(x+12,46,4,9,ink);cv_rect(x+22,46,4,9,ink);
    if(lane==1){
        cv_rect(x+4,34,14,11,AJ_FG);cv_line_t(x+15,36,x+41,22,AJ_FG,3);
        cv_line_t(x+18,y+14,x+20+active*5,34,ink,2);
    }else if(lane==3){
        cv_rect(x+1,42,19,9,0xee89);cv_rect(x+25,38,16,10,0xee89);
        cv_line_t(x+12,y+16,x+2,active?41:28,AJ_FG,2);
        cv_line_t(x+23,y+16,x+38,active?24:37,AJ_FG,2);
        cv_rect(x+30,27,16,2,ink);
    }else{
        cv_rect(x+1,38,40,8,AJ_FG);
        for(int key=1;key<8;key++)cv_rect(x+key*5,38,2,lane==0?5:7,AJ_BG);
        cv_rect(x+(active?24:14),35,5,5,ink);
    }
    cv_text(x,63,&AF_S,names[lane],ink);
}
// Editor readback for USB controllers and hardware verification.
static void jam_report(void){
    uint8_t notes[8][4];unsigned stored=aj_export(notes);
    ed_b(1);ed_b(playing);ed_b(recording);ed_b(waiting);ed_b(step);
    ed_b(count[0]);ed_b(count[1]);ed_b(lead_note);ed_b(stored);
    for(unsigned i=0;i<stored;i++){ed_b(notes[i][0]);ed_b(notes[i][1]);ed_b((notes[i][3]+3)/4);}
}
// SysEx 112: optional style for a stopped audition, never saves. Counters cover the last transport run.
static void jam_timing_report(const uint8_t *args,unsigned n){
    if(n && !playing && args[0]<NELEM(band_styles)){
        knobs.style=args[0];
        if(n>1 && args[1]<aj_progression_count())knobs.progression=args[1];
        if(n==4){
            int bpm=args[2]+128*args[3];
            if(bpm>=40 && bpm<=220){knobs.tempo=bpm;cell_ms=(15000+bpm/2)/bpm;}
        }
        config_apply();apply_band();
    }
    ed_b(applied_style);ed_b(playing);ed_b(knobs.tempo);ed_b(knobs.tempo>>7);
    uint32_t values[]={timed_steps,latest_dispatch,late_steps};
    for(unsigned i=0;i<NELEM(values);i++)for(int shift=0;shift<32;shift+=7)ed_b(values[i]>>shift);
    ed_b(knobs.progression);
}
// Called once per main-loop pass. The matrix scanner dithers brightness between passes.
static void jam_lights(uint32_t now,uint32_t keys,uint32_t buttons){
    uint8_t lit[FM1_NCOL]={0},breath[FM1_NCOL]={0},dim[FM1_NCOL]={0},mid[FM1_NCOL]={0};
    if(fm1_led_anim_on())return;
#ifdef FM1_LED_TRANSPORT_PHASE
    unsigned elapsed=now-beat_start;
    unsigned phase=playing?(elapsed*knobs.tempo*128u/7500u+512u)&1023u:0;
    FM1_LED_TRANSPORT_PHASE(playing?(int)phase:-1);
#endif
    for(int b=0;b<NB;b++){
        led_put(lit,panel.btn[b],button(buttons,b));
        led_put(dim,panel.btn[b],b!=B_PLAY && b!=B_REC);
    }
    if(playing)breath[LED_PLAY_GREEN>>3]|=1u<<(LED_PLAY_GREEN&7);
    else led_put(dim,panel.btn[B_PLAY],1);
    led_put(lit,panel.btn[B_REC],recording);
    led_put(lit,panel.btn[B_SEQ],knobs.automatic);
    led_put(lit,panel.btn[B_GLO],config_page);
    int drums=stage==VIEW_DRUMS && !config_page;
    led_put(lit,panel.btn[B_EDIT],drums && drum_page_edit);
    uint32_t replyKeys=0;
    for(int lane=0;lane<GATE_COUNT;lane++){
        if(!gates[lane].end || gates[lane].track!=LEAD)continue;
        int k=gates[lane].pitch-53-12*knobs.oct;
        if(k>=0 && k<27)replyKeys|=1u<<k;
    }
    for(int k=0;k<27;k++){
        int id=14+k,white=!key_black(k),slot=key_place(k);
        led_put(lit,id,((keys|replyKeys)>>k)&1);
        if(!white)continue;
        if(button(buttons,B_SCL))led_put(mid,id,slot<8);
        else if(drums && drum_page_edit){
            led_put(mid,id,rhythm.pattern[rhythm.bank][rhythm.pad]>>slot&1);
            led_put(lit,id,playing && slot==step);
        }else if(drums || button(buttons,B_FX)){
            led_put(mid,id,slot==rhythm.pad);
            led_put(lit,id,pad_time[slot] && now-pad_time[slot]<100);
        }else if(playing && slot/4==step/4)led_put(breath,id,1);
    }
    for(int c=0;c<FM1_NCOL;c++){
        fm1_led[c]=lit[c];fm1_led_dim[c]=dim[c]&~breath[c];
        fm1_led_mid[c]=mid[c];fm1_led_breath[c]=breath[c];
    }
}
#include "posters.inc"

// Copy a pre-drawn four-colour poster into the current half-frame. Only the
// character on the right bounces; the lettering stays still while playing.
static void draw_poster(int style,uint32_t now){
    if(style>=14){
        const uint16_t *ink=theme_color[style];
        cv_rect(0,18,240,52,ink[0]);
        cv_text(6,26,&AF_L,aj_style(style),ink[2]);
        int pulse=playing && now-beat_start<100?3:0;
        if(style==14){ // Acid: a resonant squiggle across a miniature step grid.
            for(int i=0;i<8;i++){int y=40+(i%3-1)*(7+pulse);
                cv_line_t(158+i*9,y,167+i*9,40+((i+1)%3-1)*(7+pulse),ink[1],3);}
        }else if(style==15){ // Electro: an 808 robot with blinking meter eyes.
            cv_rect(175,25,49,35,ink[1]);cv_rect(180,32,12,5+pulse,ink[0]);
            cv_rect(205,32,12,5+pulse,ink[0]);cv_rect(188,50,18,3,ink[0]);
        }else{ // Jungle: eight slices, with the playing head moving across them.
            for(int i=0;i<8;i++){int h=10+((i*7)%21);
                cv_rect(158+i*10,58-h,7,h,playing && step/2==i?ink[2]:ink[1]);}
        }
        return;
    }
    const uint8_t *src=theme_poster[style];
    uint16_t ink[4];
    for(int n=0;n<4;n++)ink[n]=swap16(theme_color[style][n]);
    int lift=playing && now-beat_start<100?2:0;
    for(int y=0;y<52;y++){
        uint16_t *dst=cv_px+(18+y)*240;
        for(int j=0;j<60;j++){
            int row=y+(j>=40?lift:0);
            unsigned v=row<52?src[row*60+j]:0;
            for(int k=0;k<4;k++){*dst++=ink[v&3];v>>=2;}
        }
    }
}
static void draw_knobs(int style,uint32_t now,uint32_t buttons){
    static const char *const labels[][4]={
        {"Tempo","Variation","Density","Lead vol"},{"Lead vol","Bass vol","Chord vol","Drum vol"},
        {"Kit","Pad","Bank","Decay"},{"Root","Scale","Smart key","Lead vol"}};
    static const char *const roots[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B","Style"};
    static const char *const modes[]={"Style","Major","Nat min","Harm min","Maj pent","Min pent","Dorian","Mixolyd","Lydian","Miyako","Blues"};
    int page=config_page?3:stage==VIEW_DRUMS?2:stage==VIEW_TRACKS?1:0;
    int tune=page==2 && button(buttons,B_ENV);
    int values[4]={knobs.tempo,knobs.variation,knobs.density,knobs.level};
    const char *value[4]={0};
    char bank[2]={(char)('A'+(pending_bank>=0?pending_bank:rhythm.bank)),0};
    if(page==1){values[0]=knobs.level;values[1]=rhythm.bass;values[2]=rhythm.chord;values[3]=rhythm.drums;}
    if(page==2){value[0]=track_name(KIT);value[1]=pad_name[rhythm.pad];value[2]=bank;values[3]=tune?rhythm.tune:rhythm.decay;}
    if(page==3){value[0]=roots[knobs.key];value[1]=modes[knobs.scale];value[2]=knobs.smart?"On":"Off";}
    for(int i=0;i<4;i++){
        char number[10],trim[20],id[]="K1";id[1]+=i;
        if(!value[i]){fmt_int(number,values[i]);value[i]=number;}
        int active=i==touched_knob && (int32_t)(knob_until-now)>0;
        int x=i*60;
        uint16_t bg=active?theme_color[style][2]:theme_color[style][0];
        uint16_t fg=active?theme_color[style][0]:theme_color[style][2];
        const char *label=tune && i==3?"Tune":labels[page][i];
        if(active){
            cv_rect(5,9,230,65,theme_color[style][0]);
            cv_rect(5,9,4,65,theme_color[style][1]);
            int edge=cv_text(16,15,&AF_M,id,theme_color[style][3]);
            cv_text(edge+10,15,&AF_M,label,theme_color[style][2]);
            const char *full=value[i];
            const aafont_t *face=large_face_has(full) && ink_w(&AF_L,full)<=207?&AF_L:&AF_M;
            cv_text(16,36,face,full,theme_color[style][2]);
        }
        cv_rect(x,84,59,36,bg);
        cv_text(x+3,84,&AF_S,id,active?fg:theme_color[style][3]);
        text_fit(trim,sizeof trim,value[i],&AF_S,37);
        cv_text(x+20,84,&AF_S,trim,fg);
        cv_text(x+3,99,text_w(&AF_M,label)<=54?&AF_M:&AF_S,label,fg);
    }
}
#include "moon.inc"
static void jam_draw(void){
    // One half per pass. The panel DMA owns cv_px until the transfer completes.
    static uint32_t last;
    static uint8_t bottom;
    uint32_t now=fm1_ms;
    uint32_t buttons=fm1_in.buttons;
    jam_lights(now,fm1_in.notes|jam_remote_keys,buttons);
    if(now-last<35 || !jam_display_ready(now-last))return;
    if(playing && (int32_t)(next_ms-now)<8)return;
    last=now;
    if(stage==VIEW_MOON && !config_page && !button(buttons,B_SCL)){
        static uint8_t fresh;
        if(!bottom || !fresh) moon_sample(now);
        fresh=1;moon_draw(bottom);
        bottom=!bottom;return;
    }
    if(!bottom){
        char chord[20],next[20],scale[24],val[12];aj_names(chord,next,scale);
        cv_begin(240,120,AJ_BG);
        static const char *views[]={"PHRASE","STAGE","TRACKS","DRUMS","MOON JAM"};
        const char *page=button(buttons,B_SCL)?"CHORD MAP":config_page?"SETTINGS":views[stage];
        int theme=knobs.style;
        cv_text(5,0,&AF_M,page,AJ_FG);
        cv_text(101,2,&AF_S,knobs.automatic?"AUTO":"LOOP",AJ_BAND);
        fmt_int(val,knobs.tempo);cv_text(174,2,&AF_S,val,AJ_FG);cv_text(200,2,&AF_S,"BPM",AJ_FG);
        draw_poster(theme,now);
        int end=cv_text(5,71,&AF_M,chord,AJ_FG);
        cv_text(end+7,73,&AF_S,next[0]?next:scale,AJ_BAND);
        const char *state=knobs.style!=applied_style?"NEXT BAR":finishing?"LET GO":recording?"REC":waiting?"NEXT BAR":
            playing && aj_loop_input()?"YOU / LOOP":playing?"BAND / REPLY":"PLAY TO START";
        cv_text(236-text_w(&AF_S,state),73,&AF_S,state,recording?AJ_YOU:AJ_FG);
        for(int i=0;i<16;i++){
            int x=6+14*i+(i/4)*2;
            cv_rect(x,92,12,i%4==0?7:4,playing && step==i?AJ_YOU:playing && step/4==i/4?theme_color[theme][3]:0x3249);
        }
        const char *map=stage==VIEW_TRACKS && !config_page?"SEL Track   ALGO Style   PRE Sound":"SEL Chords   ALGO Style   PRE Lead";
        cv_text(5,104,&AF_S,(int32_t)(notice_until-now)>0?notice:map,AJ_FG);
        cv_blit(0,0);bottom=1;return;
    }
    bottom=0;
    cv_begin(240,120,AJ_BG);
    if(button(buttons,B_SCL)){
        for(int i=0;i<8;i++){char name[20];aj_palette(i,name);int x=5+i%4*58,y=1+i/4*40;cv_rect(x,y,55,38,0x19c8);char n[4];fmt_int(n,i+1);cv_text(x+4,y+2,&AF_S,n,AJ_BAND);cv_text(x+4,y+19,&AF_S,name,AJ_FG);}
    }else if(config_page){
        char prog[48],chord[20],next[20],scale[24];aj_names(chord,next,scale);aj_progression(prog);char preset[]="P1";preset[1]+=aj_current_progression();
        cv_text(5,4,&AF_S,preset,AJ_YOU);cv_text(26,4,&AF_S,prog,AJ_FG);cv_text(8,28,&AF_M,scale,AJ_BAND);
        cv_text(8,51,&AF_S,"GLO / HOME   Back",AJ_FG);
        cv_text(8,67,&AF_S,knobs.smart?"WHITE KEYS: SCALE":"KEYBOARD: CHROMATIC",AJ_YOU);
    }else if(stage==VIEW_STAGE){
        for(int i=0;i<4;i++){stage_player(i,now);cv_rect(8+i*58,80,44,3,flash_at[i] && now-flash_at[i]<150?AJ_YOU:0x3249);}
    }else if(stage==VIEW_TRACKS){
        const char *parts[]={"LEAD","BASS","CHORD","DRUMS"};
        cv_rect(0,66,240,17,0x19c8);cv_text(4,67,&AF_S,parts[selected_track],AJ_YOU);
        cv_text(58,67,&AF_S,track_name(selected_track),AJ_FG);
        cv_text(201,67,&AF_S,choices[applied_style][selected_track]?"USER":"AUTO",AJ_BAND);
        const char *names[]={"KICK","SNAR","HATS","BASS","CHRD","LEAD"};
        for(int lane=0;lane<6;lane++){
            int y=lane*11;cv_text(4,y,&AF_S,names[lane],AJ_FG);
            for(int i=0;i<16;i++)cv_rect(47+i*12,y+2,i%4==3?7:10,6,
                timeline[lane]>>i&1?(lane<3?AJ_YOU:AJ_BAND):playing && step==i?AJ_FG:0x3249);
        }
    }else if(stage==VIEW_DRUMS){

        char bank[]="A > A";bank[0]+=rhythm.bank;bank[4]+=pending_bank>=0?pending_bank:rhythm.bank;
        cv_text(5,3,&AF_M,drum_page_edit?"STEP EDIT":"DRUM PADS",AJ_FG);
        cv_text(156,7,&AF_S,track_name(KIT),AJ_BAND);
        cv_text(6,29,&AF_S,pad_name[rhythm.pad],AJ_YOU);cv_text(156,29,&AF_S,bank,AJ_FG);
        for(int i=0;i<16;i++){
            int lit=drum_page_edit?(rhythm.pattern[rhythm.bank][rhythm.pad]>>i&1):
                pad_time[i] && now-pad_time[i]<170;
            int x=6+i%8*28,y=43+i/8*18;
            cv_rect(x,y,24,15,lit?AJ_YOU:0x3249);char label[4];fmt_int(label,i+1);cv_text(x+4,y,&AF_S,label,lit?AJ_BG:AJ_FG);
            if(playing && drum_page_edit && step==i)cv_rect(x,y+14,24,2,AJ_BAND);
        }
    }else{
        int low=127,high=0;
        for(int r=0;r<2;r++)for(int j=0;j<count[r];j++){
            int p=bars[r][j].pitch;if(p<low)low=p;if(p>high)high=p;
        }
        for(int row=0;row<2;row++){
            int y=row*40;cv_rect(42,y,193,37,0x1106);
            for(int col=0;col<8;col++)cv_rect(45+col*24,y,1,37,0x21c8);
            cv_text(5,y+3,&AF_S,row?"BAND":"YOU",row?AJ_BAND:AJ_YOU);
            for(int j=0;j<count[row];j++){
                int len=bars[row][j].length;
                if(!row && (recording || aj_loop_input()) && bars[row][j].tag && record_cell)
                    len=clamp((int)((now-record_start)/record_cell)-bars[row][j].start+1,1,32-bars[row][j].start);
                cv_rect(45+bars[row][j].start*6,y+25-((bars[row][j].pitch-low)*21/(high>low?high-low:1)),len*6-1,3,row?AJ_BAND:AJ_YOU);
            }
        }
    }
    draw_knobs(knobs.style,now,buttons);
    cv_blit(0,120);
}

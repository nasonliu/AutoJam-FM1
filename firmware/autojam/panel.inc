// SPDX-License-Identifier: GPL-3.0-only
// The main loop owns the phrase engine and panel. Only the audio ISR touches voices.
#include "engine.h"
enum { LEAD, BASS, CHORD, KIT };
#include "band.inc"
static struct {
    int tempo,variation,density,level,style,key,scale,progression,oct,tone,automatic,smart;
} knobs={100,75,100,94,9,12,0,0,0,0,1,0};
static struct { uint8_t pitch,start,length,tag; } bars[2][32];
static uint8_t count[2], stage,playing,recording,finishing,waiting,step,config_page;
static uint8_t keys_down[27], lead_note;
static uint32_t old_buttons,old_keys,next_ms,cell_ms,last_step,record_start,record_cell;
static uint32_t flash_at[4],notice_until;
static char notice[34];
static uint32_t rand_state=210731;
static void tell(const char *s){str_cpy(notice,s,sizeof notice);notice_until=fm1_ms+1300;}
static void config_apply(void){aj_config(knobs.style,knobs.key,knobs.scale,knobs.progression,knobs.automatic,knobs.variation);}
static int button(uint32_t mask,int b){return (mask >> panel.btn[b]) & 1;}
enum {VIEW_PHRASE,VIEW_STAGE,VIEW_TRACKS,VIEW_DRUMS,VIEW_COUNT};
static struct {
    uint16_t pattern[4][16];
    uint8_t bank, pad, kit, tune, decay, bass, chord, drums;
} rhythm={.tune=64,.decay=64,.bass=102,.chord=92,.drums=111};
static int applied_style=-1,pending_bank=-1;
static uint8_t drum_page_edit;
static uint16_t timeline[6],bar_number;
static uint32_t pad_time[16],step_duration;
static band_sound lead_patch;
static void apply_mix(void){
    // Balance the plucked/string patches against the sustained bass presets.
    static const uint8_t lead_trim[]={0,2,6,16,14,0,0,0,0,0,12,21,6,0};
    int style=aj_current_style();
    trk[LEAD].p[P_LEVEL]=knobs.level?clamp(knobs.level+(knobs.tone?0:lead_trim[style]),1,127):0;
    trk[BASS].p[P_LEVEL]=rhythm.bass;
    trk[CHORD].p[P_LEVEL]=rhythm.chord?clamp(rhythm.chord+(style==4?16:0),1,127):0;trk[KIT].p[P_LEVEL]=rhythm.drums;
}
static void apply_kit(void){
    trk[KIT].p[P_E0]=rhythm.kit?kit_codes[rhythm.kit-1]:band_styles[applied_style].kit;
    trk[KIT].p[P_E1]=rhythm.tune; trk[KIT].p[P_E3]=rhythm.decay;
}
static void set_tone(void){
    lead_patch=lead_choice(knobs.tone,band_styles[aj_current_style()].lead);
    load_sound(LEAD,lead_patch);apply_mix();
}
static void apply_band(void){
    applied_style=aj_current_style();
    const arrangement *a=&band_styles[applied_style];
    set_tone();load_sound(BASS,a->bass);load_sound(CHORD,a->chord);
    trk[CHORD].p[P_VOICE]=V_POLY;apply_kit();apply_mix();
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
static unsigned duration(int cell,unsigned base){
    int swing=knobs.automatic?band_styles[applied_style].swing:0;
    return (base*(100+(cell%4<2?swing:-swing))+50)/100;
}
static struct {uint8_t pitch,track;uint32_t end;} gates[5];
static void release_lane(int lane) {
    if(!gates[lane].end) return;
    sound(gates[lane].track,gates[lane].pitch,0);
    gates[lane].end=0;
    if(!lane) lead_note=0;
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
static void trace(int row,int pitch,int pos,int len,int tag) {
    if(pos>=32 || count[row]>=32) return;
    int i=count[row]++;
    bars[row][i].pitch=pitch;bars[row][i].start=pos;
    bars[row][i].length=clamp(len,1,32-pos);bars[row][i].tag=tag;
}
static void finish_record(uint32_t now) {
    aj_record(now); recording=finishing=0; waiting=1;
}
static void transport(uint32_t now){
    playing=!playing;
    aj_transport(playing,now);
    step=15;next_ms=now;bar_number=0;
    if(!playing){
        for(int i=0;i<5;i++)release_lane(i);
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
        play_drum(pad_note[slot],116,lane,now);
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
        sound(LEAD,n,104);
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
    if(!step){
        aj_bar();if(applied_style!=aj_current_style())apply_band();
        if(pending_bank>=0){rhythm.bank=pending_bank;pending_bank=-1;}
        memset(timeline,0,sizeof timeline);count[1]=0;waiting=0;bar_number++;
    }
    step_duration=duration(step,cell_ms);
    const arrangement *a=&band_styles[applied_style];
    aj_beat beat; aj_step(step,&beat);
    uint8_t velocities[82]={0};
    uint8_t pitches[]={36,a->backbeat,a->cymbal};
    for(int i=0;i<3;i++)velocities[pitches[i]]=beat.drums[i].velocity;
    if(a->percussion>>step&1)velocities[a->accent_note]=68;
    if(bar_number%4==0 && step>=14 && applied_style!=2 && applied_style!=11)
        velocities[step==14?45:48]=step==14?76:90;
    for(int i=0;i<16;i++)if(rhythm.pattern[rhythm.bank][i]>>step&1)velocities[pad_note[i]]=112;
    for(int n=35;n<=81;n++)if(velocities[n]){
        int lane=n==36?0:(n==38 || n==39 || n==37 || n==45 || n==48)?1:2;
        play_drum(n,velocities[n],lane,now);
    }
    hit(1,BASS,beat.bass,now);
    for(int i=0;i<3;i++)hit(i+2,CHORD,beat.harmony[i],now);
    rand_state=rand_state*1664525u+1013904223u;
    if(!recording && !waiting && beat.lead.velocity &&
       (!(step%4) || (int)(rand_state>>24)*100/256<knobs.density)){
        hit(0,LEAD,beat.lead,now);trace(1,beat.lead.note,step,(beat.lead.gate+3)/4,0);
    }
}
// Slot D is written only by SAVE. Existing Felucca projects require a second press.
struct jam_session {uint32_t magic; typeof(knobs) controls; uint8_t count,notes[8][4];};
struct band_session {struct jam_session motif;typeof(rhythm) rhythm_data;};
static uint32_t confirm_until;
static void save_session(void){
    if(playing){tell("STOP BEFORE SAVE");return;}
    struct band_session saved={0};
    struct jam_session data={0};
    int old=st_load(OBJ_PROJECT0+3,&saved,sizeof saved); data=saved.motif;
    if(project_used(3) && ((old!=(int)sizeof data && old!=(int)sizeof saved) || data.magic!=0x314d4a41) &&
       (int32_t)(confirm_until-fm1_ms)<=0){confirm_until=fm1_ms+2500;tell("REPLACE SLOT D? SAVE AGAIN");return;}
    data.magic=0x314d4a41;data.controls=knobs;data.count=aj_export(data.notes);
    saved.motif=data;saved.rhythm_data=rhythm;
    tell(flash_ok && st_save(OBJ_PROJECT0+3,&saved,sizeof saved)==0?"SESSION SAVED":"SAVE FAILED");
}
static void jam_boot(void){
    aj_init();
    struct band_session saved={0};
    int size=flash_ok?st_load(OBJ_PROJECT0+3,&saved,sizeof saved):-1;
    struct jam_session data=saved.motif;
    if((size==sizeof data || size==sizeof saved) && data.magic==0x314d4a41 &&
       data.controls.tempo>=40 && data.controls.tempo<=220 && data.controls.tone>=0 && data.controls.tone<=lead_count() &&
       data.controls.style>=0 && data.controls.style<14 && aj_import(data.notes,data.count)){
        knobs=data.controls;
        if(size==sizeof saved && saved.rhythm_data.bank<4 && saved.rhythm_data.pad<16 && saved.rhythm_data.kit<=9)
            rhythm=saved.rhythm_data;
        if(size==sizeof data){static const uint8_t old_tones[]={1,13,19,24,29,43};knobs.tone=old_tones[clamp(knobs.tone,0,5)];}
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
        stage=config_page=0;
        if(!playing)transport(now);
        if(recording){finishing=1;}
        else{release_lane(0);aj_record(now);count[0]=0;recording=1;waiting=0;}
    }
    if(button(pressed,B_HOME)){if(config_page)config_page=0;else stage=(stage+1)%VIEW_COUNT;}
    if(button(pressed,B_GLO))config_page=!config_page;
    if(button(pressed,B_SEQ) && !recording){knobs.automatic=!knobs.automatic;config_apply();}
    if(button(pressed,B_ARP)){knobs.progression^=1;config_apply();control_value("PROGRESSION P",knobs.progression+1);}
    if(button(pressed,B_OCTUP))knobs.oct=clamp(knobs.oct+1,-2,2);
    if(button(pressed,B_OCTDN))knobs.oct=clamp(knobs.oct-1,-2,2);
    int s=panel_enc(EN_ALGO);
    if(s){knobs.style=(knobs.style+s%14+14)%14;config_apply();
        if(!playing)apply_band();tell(aj_style(knobs.style));}
    s=panel_enc(EN_PRESET);if(s){knobs.tone=clamp(knobs.tone+s,0,lead_count());set_tone();tell(knobs.tone?ENGINES[lead_patch.engine]->presets[lead_patch.patch].name:"AUTO TIMBRE");}
    s=panel_enc(EN_SELECT);if(s){knobs.progression=s>0;config_apply();control_value("PROGRESSION P",knobs.progression+1);}
    for(int i=0;i<4;i++){
        s=panel_enc(EN_K1+i);if(!s)continue;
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
            if(i==0){rhythm.kit=clamp(rhythm.kit+s,0,9);apply_kit();}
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
    for(int i=0;i<5;i++)if(gates[i].end && (int32_t)(now-gates[i].end)>=0)release_lane(i);
    if(playing && (int32_t)(now-next_ms)>=0){
        advance(now);next_ms+=step_duration;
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
static void jam_draw(void){
    static uint32_t last;
    uint32_t now=fm1_ms;if(now-last<65)return;last=now;
    uint32_t keys=fm1_in.notes,buttons=fm1_in.buttons;
    uint8_t leds[FM1_NCOL]={0};
    led_put(leds,panel.btn[B_PLAY],playing);led_put(leds,panel.btn[B_REC],recording);
    for(int k=0;k<27;k++)led_put(leds,14+k,(keys>>k&1) || (lead_note && lead_note==53+k+12*knobs.oct) ||
           (button(buttons,B_SCL) && !key_black(k) && key_place(k)<8));
    for(int c=0;c<FM1_NCOL;c++)fm1_led[c]=leds[c];
    char chord[20],next[20],scale[24],val[12];aj_names(chord,next,scale);
    cv_begin(240,120,AJ_BG);
    cv_text(8,4,&AF_M,"AutoJam",AJ_FG);cv_text(92,6,&AF_S,knobs.automatic?"AUTO":"LOOP",AJ_BAND);
    fmt_int(val,knobs.tempo);cv_text(188,6,&AF_S,val,AJ_FG);
    cv_text(8,30,&AF_L,chord,AJ_FG);cv_text(115,37,&AF_M,next[0]?next:scale,AJ_BAND);
    cv_text(8,69,&AF_M,finishing?"RELEASE KEYS":recording?"YOU / RECORDING":waiting?"NEXT BAR":playing && aj_loop_input()?"YOU / LOOP":playing?"BAND / REPLY":"PLAY TO START",recording?AJ_YOU:AJ_BAND);
    cv_text(8,96,&AF_S,aj_style(aj_current_style()),AJ_FG);
    for(int i=0;i<4;i++)cv_rect(158+i*17,99,12,5,playing && i==step/4?AJ_YOU:0x32aa);
    cv_blit(0,0);cv_begin(240,120,AJ_BG);
    if(button(buttons,B_SCL)){
        for(int i=0;i<8;i++){char name[20];aj_palette(i,name);cv_text(5+i%4*59,8+i/4*31,&AF_S,name,AJ_YOU);}
    }else if(config_page){
        char prog[48];aj_progression(prog);cv_text(8,4,&AF_S,prog,AJ_FG);cv_text(8,28,&AF_M,scale,AJ_BAND);
        cv_text(8,52,&AF_S,"K1 root    K2 scale    K3 smart keys",AJ_FG);
        cv_text(8,74,&AF_S,knobs.smart?"WHITE KEYS: SCALE":"KEYBOARD: CHROMATIC",AJ_YOU);
    }else if(stage==VIEW_STAGE){
        for(int i=0;i<4;i++)stage_player(i,now);
    }else if(stage==VIEW_TRACKS){
        const char *names[]={"KICK","SNAR","HATS","BASS","CHRD","LEAD"};
        for(int lane=0;lane<6;lane++){
            int y=2+lane*14;cv_text(4,y,&AF_S,names[lane],AJ_FG);
            for(int i=0;i<16;i++)cv_rect(47+i*12,y+2,9,6,
                timeline[lane]>>i&1?(lane<3?AJ_YOU:AJ_BAND):playing && step==i?AJ_FG:0x3249);
        }
    }else if(stage==VIEW_DRUMS){
        int kit=0;while(kit<8 && kit_codes[kit]!=trk[KIT].p[P_E0])kit++;
        char bank[]="A > A";bank[0]+=rhythm.bank;bank[4]+=pending_bank>=0?pending_bank:rhythm.bank;
        cv_text(5,3,&AF_M,drum_page_edit?"STEP EDIT":"DRUM PADS",AJ_FG);
        cv_text(156,7,&AF_S,kit_names[kit],AJ_BAND);
        cv_text(6,29,&AF_S,pad_name[rhythm.pad],AJ_YOU);cv_text(156,29,&AF_S,bank,AJ_FG);
        for(int i=0;i<16;i++){
            int lit=drum_page_edit?(rhythm.pattern[rhythm.bank][rhythm.pad]>>i&1):
                pad_time[i] && now-pad_time[i]<170;
            int x=6+i%8*28,y=50+i/8*17;
            cv_rect(x,y,24,12,lit?AJ_YOU:0x3249);
            if(playing && drum_page_edit && step==i)cv_rect(x,y+12,24,2,AJ_BAND);
        }
    }else{
        int low=127,high=0;
        for(int r=0;r<2;r++)for(int j=0;j<count[r];j++){
            int p=bars[r][j].pitch;if(p<low)low=p;if(p>high)high=p;
        }
        for(int row=0;row<2;row++){
            int y=row*39;cv_text(5,y+3,&AF_S,row?"BAND":"YOU",row?AJ_BAND:AJ_YOU);
            for(int j=0;j<count[row];j++){
                int len=bars[row][j].length;
                if(!row && (recording || aj_loop_input()) && bars[row][j].tag && record_cell)
                    len=clamp((int)((now-record_start)/record_cell)-bars[row][j].start+1,1,32-bars[row][j].start);
                cv_rect(45+bars[row][j].start*6,y+25-((bars[row][j].pitch-low)*21/(high>low?high-low:1)),len*6-1,3,row?AJ_BAND:AJ_YOU);
            }
        }
    }
    cv_text(7,91,&AF_S,(int32_t)(notice_until-now)>0?notice:(stage==VIEW_DRUMS?"K1 kit K2 pad K3 bank EDIT grid":stage==VIEW_TRACKS?"K1 lead K2 bass K3 chord K4 kit":"REC motif   SEL chords   HOME view"),AJ_FG);
    cv_blit(0,120);
}

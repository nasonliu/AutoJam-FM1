// SPDX-License-Identifier: GPL-3.0-only
typedef struct { uint8_t engine, patch; } band_sound;
typedef struct { band_sound sounds[3]; uint8_t kit, backbeat, cymbal, swing; } arrangement;
// Felucca equivalents of the original lead, round bass and harmony patches.
static const arrangement band_styles[] = {
    {{{12,0},{12,2},{12,0}},DK_COUNT+8,38,42,8},  // Lo-fi
    {{{12,0},{12,2},{9,2}},DK_COUNT+31,38,51,33}, // Swing
    {{{12,1},{12,2},{8,0}},DK_COUNT+30,37,42,0},  // Ambient
    {{{9,2},{12,2},{0,8}},0,37,42,0},   // Bluegrass
    {{{12,5},{12,2},{9,2}},DK_COUNT+22,37,70,0},  // Bossa
    {{{3,0},{12,2},{3,0}},DK_COUNT+25,38,42,0},   // 8-bit
    {{{12,3},{12,2},{12,4}},DK_COUNT+24,38,42,0}, // Synthwave
    {{{7,0},{12,2},{12,0}},9,38,42,0},  // R&B
    {{{12,3},{12,2},{12,3}},10,38,42,0},// Rock
    {{{12,0},{12,2},{7,0}},0,38,42,0},  // Pop
    {{{12,5},{12,2},{9,2}},0,37,42,0},  // Chinese
    {{{12,1},{12,2},{12,4}},0,37,42,0}, // Miyako
    {{{9,2},{12,2},{0,8}},0,37,42,0},   // Americana
    {{{12,3},{12,2},{12,0}},DK_COUNT+31,38,51,33} // Blues
};
static const uint8_t kit_codes[]={0,4,5,6,7,8,9,10,11};
#define KIT_CHOICES (9 + (int)DS_NKITS)
static int kit_code(int index){ return index <= 9 ? kit_codes[index-1] : DK_COUNT + index-10; }
static const uint8_t pad_note[]={36,38,42,46,39,37,45,49,51,56,64,75,41,48,44,54};
static const char *const pad_name[]={"KICK","SNARE","CL HAT","OP HAT","CLAP","RIM","TOM","CRASH","RIDE","BELL","CONGA","CLAVE","LO TOM","HI TOM","PEDAL","SHAKER"};
// Zero chooses the arrangement. The other positions browse named factory patches.
static const uint8_t sound_banks[]={0,2,3,6,7,9,12,4,5,8,11};
#include "sloop_sounds.inc"
static int sound_count(void){
    int total=0;
    for(unsigned i=0;i<NELEM(sound_banks);i++)total+=preset_shown(sound_banks[i]);
    return total+NELEM(sloop_sounds);
}
static band_sound sound_choice(int index,band_sound fallback){
    if(index>0)for(unsigned i=0;i<NELEM(sound_banks);i++){
        int bank=sound_banks[i],n=preset_shown(bank);
        if(index<=n){
            unsigned patch=0;
            while(preset_orig(ENGINES[bank],patch)!=patch || --index)patch++;
            return (band_sound){bank,patch};
        }
        index-=n;
    }
    if(index>0 && index<=(int)NELEM(sloop_sounds))return (band_sound){sloop_sounds[index-1].engine,128+index-1};
    return fallback;
}
static void load_sound(int track,band_sound s){
    if(trk[track].eng_req!=s.engine)set_engine_of(&trk[track],s.engine);
    track_t *t=&trk[track];
    if(s.patch<128){apply_preset_to(t,s.patch);return;}
    unsigned i=s.patch-128;
    apply_preset_to(t,0);
    uint32_t flags=irq_save();
    sound_values(t,&sloop_sounds[i].preset);
    for(int k=0;k<8 && sloop_sounds[i].extra[k];k+=2)
        t->p[sloop_sounds[i].extra[k]-1]=sloop_sounds[i].extra[k+1];
    irq_restore(flags);
}

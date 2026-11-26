// SPDX-License-Identifier: GPL-3.0-only
// Preset indices refer to the pinned Felucca engine banks.
typedef struct { uint8_t engine, patch; } band_sound;
typedef struct {
    band_sound lead, bass, chord;
    uint8_t kit, backbeat, cymbal, swing;
    uint16_t percussion;  // extra percussion accents over the phrase engine's beat
    uint8_t accent_note;
} arrangement;
static const arrangement band_styles[] = {
    {{12,0},{0,7},{2,1}, 9,37,42,8, 0x4000,46},   // Lo-fi
    {{7,1},{0,2},{12,0}, 0,38,51,33,0x1010,44},  // swing ride and pedal hat
    {{2,4},{0,7},{0,1}, 9,37,46,0, 0x0001,49},   // ambient swell
    {{9,2},{0,2},{0,8}, 0,37,42,0, 0x1010,37},   // bluegrass chop
    {{12,5},{0,7},{9,2},11,37,42,0, 0x1249,75},  // bossa clave
    {{3,0},{3,1},{3,2}, 6,38,44,0, 0x4000,56},  // chip
    {{0,9},{6,0},{0,3}, 4,38,46,0, 0x1010,39},  // synthwave
    {{12,0},{0,7},{7,2},9,39,42,0, 0x0800,38},  // R&B
    {{6,2},{0,2},{7,4},10,38,51,0, 0x0001,49},  // rock
    {{12,0},{0,2},{2,2},10,38,42,0,0x1000,39},  // pop
    {{9,4},{0,7},{0,8},11,37,42,0,0x0101,64},   // Chinese pentatonic
    {{9,2},{0,7},{2,4},11,37,46,0,0x0001,45},   // Miyako
    {{0,8},{0,2},{7,0}, 0,37,42,0,0x1000,46},   // Americana
    {{7,4},{12,2},{7,1},0,38,51,33,0x1010,44}    // blues shuffle
};
static const uint8_t kit_codes[]={0,4,5,6,7,8,9,10,11};
static const char *const kit_names[]={"STD","80","10","66","55","77","DEEP","TIGHT","PERC"};
static const uint8_t pad_note[]={36,38,42,46,39,37,45,49,51,56,64,75,41,48,44,54};
static const char *const pad_name[]={"KICK","SNARE","CL HAT","OP HAT","CLAP","RIM","TOM","CRASH","RIDE","BELL","CONGA","CLAVE","LO TOM","HI TOM","PEDAL","SHAKER"};
// Zero chooses the arrangement. The other positions browse named factory patches.
static const uint8_t lead_banks[]={0,2,3,6,7,9,12};
static int lead_count(void){
    int total=0;
    for(unsigned i=0;i<NELEM(lead_banks);i++)total+=ENGINES[lead_banks[i]]->npresets;
    return total;
}
static band_sound lead_choice(int index,band_sound fallback){
    if(index>0)for(unsigned i=0;i<NELEM(lead_banks);i++){
        int bank=lead_banks[i],n=ENGINES[bank]->npresets;
        if(index<=n)return (band_sound){bank,index-1};
        index-=n;
    }
    return fallback;
}
static void load_sound(int track,band_sound s){
    if(trk[track].eng_req!=s.engine)set_engine_of(&trk[track],s.engine);
    apply_preset_to(&trk[track],s.patch);
}

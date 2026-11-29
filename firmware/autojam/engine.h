// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { uint8_t note, velocity, gate; } aj_hit;
typedef struct { aj_hit drums[3], bass, harmony[3], lead, leadChord[2]; uint8_t slide, slice; } aj_beat;
int aj_circle(char labels[4][20],int *slot,int *root);
unsigned aj_export(uint8_t out[8][4]);
int aj_import(const uint8_t in[8][4],unsigned count);
void aj_init(void);
void aj_transport(int play, uint32_t now);
void aj_record(uint32_t now);
void aj_key(int note,int tag,int on,uint32_t now,int cell,int step);
void aj_config(int style,int key,int scale,int progression,int automatic,int variation);
void aj_choose(int slot);
void aj_drum(int drum,int step);
void aj_bar(void);
void aj_step(int step,aj_beat *out);
const char *aj_style(int style);
void aj_names(char *chord,char *next,char *scale);
int aj_current_style(void);
int aj_current_progression(void);
int aj_progression_count(void);
int aj_root(void);
void aj_progression(char *name);
int aj_loop_input(void);
void aj_palette(int i,char *name);
int aj_cell_key(int note);
#ifdef __cplusplus
}
#endif

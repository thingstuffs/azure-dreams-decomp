#ifndef TOWN_PERSON_EFFECTS_H
#define TOWN_PERSON_EFFECTS_H

#include "common.h"

void spawn_person_offset_effect(void *source_data, u32 angle);
void spawn_person_radial_effects(void *source);

extern u8 D_800CC524;
extern s32 D_800D62AC[];
extern s32 D_800D6CF0[];
typedef struct {
    s16 unk0;
    s16 x;
    s16 unk4;
    s16 y;
    s16 unk8;
    u16 z;
    s32 a;
    s32 b;
    s16 unk14;
    s16 c;
} PersonRadialEffectSource;

#endif

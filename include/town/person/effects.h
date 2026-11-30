#ifndef TOWN_PERSON_EFFECTS_H
#define TOWN_PERSON_EFFECTS_H

#include "common.h"

void spawn_person_offset_effect(void *source_data, u32 angle);
void spawn_person_radial_effects(void *source);

extern u8 D_800CC524;
extern s32 D_800D62AC[];
extern s32 D_800D6CF0[];
#endif

#ifndef TOWN_OVL_6510C0_H
#define TOWN_OVL_6510C0_H
#include "common.h"

struct TownObjectSet;

extern u8 D_800173B4[];
extern u8 D_80017474[];

void *apply_selected_scene_entry(struct TownObjectSet *, s32, s32);
#endif

#ifndef TOWN_OVL_64B0C0_H
#define TOWN_OVL_64B0C0_H
#include "common.h"

struct TownObjectSet;

extern s32 func_80016CB0(void *, void *, s32, s32);
extern u8 aunt_house_response_entries[];
extern u8 aunt_house_flag_conditions[];

void *apply_selected_scene_entry(struct TownObjectSet *, s32, s32);
#endif

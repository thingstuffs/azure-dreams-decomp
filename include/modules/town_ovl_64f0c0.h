#ifndef TOWN_OVL_64F0C0_H
#define TOWN_OVL_64F0C0_H
#include "common.h"

struct TownObjectSet;

extern char pop_house_selected_position_entries[];
extern char pop_house_entry_required_flags[];
extern s32 D_8001766C;

void *apply_selected_scene_entry(struct TownObjectSet *, s32, s32);
#endif

#ifndef TOWN_OVL_6490C0_H
#define TOWN_OVL_6490C0_H
#include "common.h"

struct TownObjectSet;

extern u8 D_80017760[];

void *apply_selected_scene_entry(struct TownObjectSet *, s32, s32);

extern s32 scene_dispatch_first_response_entries[];
#endif

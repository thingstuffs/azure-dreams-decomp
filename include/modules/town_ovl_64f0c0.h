#ifndef TOWN_OVL_64F0C0_H
#define TOWN_OVL_64F0C0_H
#include "common.h"

struct TownObjectSet;

extern char pop_house_selected_position_entries[];
extern char pop_house_entry_required_flags[];
extern s32 pop_house_rescan_requested;

void *apply_pop_house_entry(struct TownObjectSet *, s32, s32);
#endif

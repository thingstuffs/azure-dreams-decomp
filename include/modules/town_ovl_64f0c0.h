#ifndef TOWN_OVL_64F0C0_H
#define TOWN_OVL_64F0C0_H
#include "common.h"
#include "town/scene/position_entry.h"

struct SceneObjectSet;

extern ScenePositionEntry pop_house_selected_position_entries[];
extern s16 pop_house_entry_required_flags[];
extern s32 pop_house_rescan_requested;

void *apply_pop_house_entry(struct SceneObjectSet *, s32, s32);
#endif

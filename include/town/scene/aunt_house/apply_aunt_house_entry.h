#ifndef TOWN_SCENE_AUNT_HOUSE_APPLY_AUNT_HOUSE_ENTRY_H
#define TOWN_SCENE_AUNT_HOUSE_APPLY_AUNT_HOUSE_ENTRY_H
#include "common.h"
#include "town/scene/position_entry.h"

struct SceneObjectSet;

extern ScenePositionEntry aunt_house_response_entries[];
extern s16 aunt_house_flag_conditions[];

u8 *apply_aunt_house_entry(struct SceneObjectSet *, s32, s32);
#endif

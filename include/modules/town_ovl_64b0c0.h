#ifndef TOWN_OVL_64B0C0_H
#define TOWN_OVL_64B0C0_H
#include "common.h"
#include "town/scene/position_entry.h"

struct SceneObjectSet;

extern ScenePositionEntry aunt_house_response_entries[];
extern s16 aunt_house_flag_conditions[];

void *apply_aunt_house_entry(struct SceneObjectSet *, s32, s32);
#endif

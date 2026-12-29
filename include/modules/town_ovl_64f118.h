#ifndef TOWN_OVL_64F118_H
#define TOWN_OVL_64F118_H
#include "modules/town_ovl_64f0c0.h"
#include "town/scene/position_entry.h"

struct SceneObjectSet;
extern ScenePositionEntry pop_house_cycled_position_entries[];
void *select_pop_house_response_by_floor_cycle(struct SceneObjectSet *set, s32 unused, s32 person_id);
#endif

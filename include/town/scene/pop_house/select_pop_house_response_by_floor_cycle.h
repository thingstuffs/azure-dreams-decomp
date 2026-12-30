#ifndef TOWN_SCENE_POP_HOUSE_SELECT_POP_HOUSE_RESPONSE_BY_FLOOR_CYCLE_H
#define TOWN_SCENE_POP_HOUSE_SELECT_POP_HOUSE_RESPONSE_BY_FLOOR_CYCLE_H
#include "town/scene/pop_house/pop_house_entries.h"
#include "town/scene/position_entry.h"

struct SceneObjectSet;
extern ScenePositionEntry pop_house_cycled_position_entries[];
u8 *select_pop_house_response_by_floor_cycle(struct SceneObjectSet *set, s32 unused, s32 person_id);
#endif

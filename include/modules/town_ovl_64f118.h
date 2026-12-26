#ifndef TOWN_OVL_64F118_H
#define TOWN_OVL_64F118_H
#include "modules/town_ovl_64f0c0.h"

struct SceneObjectSet;
extern char pop_house_cycled_position_entries[];
void *select_count_cycled_response(struct SceneObjectSet *forwardedValue, s32 unused, s32 forwardedData);
void *select_response_with_two_overrides(struct SceneObjectSet *set, s32 unused_1, s32 person_id, s32 unused_3);
#endif

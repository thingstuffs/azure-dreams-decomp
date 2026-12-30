#ifndef TOWN_SCENE_STABLE_GET_SCENE_COMMAND_COST_H
#define TOWN_SCENE_STABLE_GET_SCENE_COMMAND_COST_H
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
u32 get_circuit_building_price(s32 unused_query, s32 unused_param);
s32 can_afford_circuit_building(s32 query_input, s32 query_param);
#endif

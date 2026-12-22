#ifndef TOWN_SCENE_THEATER_EVENT_DATA_H
#define TOWN_SCENE_THEATER_EVENT_DATA_H

#include "common.h"
#include "town/scene/object.h"
#include "town/scene/position_entry.h"

extern s32 theater_sbs11_event_counter[];

extern ScenePositionEntry theater_stored_pair_response_entries;

extern TownObjectSet theater_object_sets[];
extern TownObjectSet *theater_active_sets;
extern u8 theater_fixed_entry_script[];
extern u8 theater_pad36_script[];
extern u8 theater_override_match_response[];

#endif

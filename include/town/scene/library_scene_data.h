#ifndef TOWN_SCENE_LIBRARY_SCENE_DATA_H
#define TOWN_SCENE_LIBRARY_SCENE_DATA_H

#include "town/scene/position_entry.h"
#include "common.h"
#include "town/scene/object.h"

extern ScenePositionEntry library_entry_fallback_response_entries[];
extern SceneObjectSet *library_active_object_sets;

extern ScenePositionEntry library_mia_bikou_position_entries[];
extern ScenePositionEntry library_active_entry_response_entries[];
extern s16 library_required_entry_flags[];
extern ScenePositionEntry library_conditional_response_entries[];
extern u8 library_entry_flag_response[];
extern ScenePositionEntry library_request_flag_response_entries[];
extern ScenePositionEntry library_counter_response_entries[];
extern u8 library_flagged_entry_script[];
extern u8 library_fixed_script[];
extern u8 library_pad16_shared_response[];

extern const u8 library_shared_response[];

#endif

#ifndef TOWN_SCENE_MAP_ENTRY_RESPONSES_H
#define TOWN_SCENE_MAP_ENTRY_RESPONSES_H

#include "common.h"
#include "town/scene/position_entry.h"

extern u8 D_8001B924[];
extern u8 D_8001B944[];
extern s32 scene_pre_dispatch_responses[];
extern s32 scene_started_dispatch_responses[];
extern u8 scene_callback_entry_indices[];
extern u8 scene_callback_coordinate_entries[];

extern ScenePositionEntry town_map_isaku_scene01_ok_response_entries[];
extern ScenePositionEntry town_map_isaku_scene01_not_ok_response_entries[];
extern ScenePositionEntry town_map_free_slot_check_response_entries[];
extern ScenePositionEntry town_map_selfi_talk_response_entries;
extern ScenePositionEntry town_map_override_response_entries;
extern ScenePositionEntry town_map_nico_ghosh_response_entries;

extern s32 scene_dispatch_started;

#endif

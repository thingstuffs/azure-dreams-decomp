#ifndef TOWN_SCENE_MAP_ENTRY_RESPONSES_H
#define TOWN_SCENE_MAP_ENTRY_RESPONSES_H

#include "common.h"
#include "town/scene/position_entry.h"

extern ScenePositionEntry scene_pre_dispatch_responses[];
extern ScenePositionEntry scene_started_dispatch_responses[];
extern u8 scene_callback_entry_indices[];
extern u8 scene_callback_coordinate_entries[];

extern ScenePositionEntry town_map_isaku_scene01_ok_response_entries[];
extern ScenePositionEntry town_map_isaku_scene01_not_ok_response_entries[];
extern ScenePositionEntry town_map_free_slot_check_response_entries[];
extern ScenePositionEntry town_map_selfi_talk_response_entries[];
extern ScenePositionEntry town_map_override_response_entries[];
extern ScenePositionEntry town_map_nico_ghosh_response_entries[];

extern s32 scene_dispatch_started;

struct SceneObjectSet;
u8 *select_response_checking_free_slots(struct SceneObjectSet *request, s32 unused, s32 person_id);
u8 *select_response_setting_selfi_talk(struct SceneObjectSet *set, s32 unused, s32 entry_key);
u8 *select_response_with_override(struct SceneObjectSet *set, s32 unused, s32 entry_id);
/* Linked copies of select_response_with_override with response entries of their own; the second tests the
 * target_flag of the entry where the others test its repeat_flag. */
u8 *select_response_with_override_b(struct SceneObjectSet *set, s32 unused, s32 entry_id);
u8 *select_response_with_second_flag_override(struct SceneObjectSet *set, s32 unused, s32 entry_id);

#endif

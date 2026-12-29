#ifndef INCLUDE_TOWN_SCENE_RECORD_QUERIES_H
#define INCLUDE_TOWN_SCENE_RECORD_QUERIES_H

#include "common.h"
#include "town/scene/history.h"
#include "town/scene/position_entry.h"

s32 can_afford_primary_price(void);

s32 get_scene_anchor_z(void);
s32 func_8001A220(void);

extern s32 scene_table_query_selected_index;
extern s32 scene_table_query_entry_offsets[3];
extern s32 scene_table_query_entry_base[3];
extern ScenePositionEntry nico_house_special_fallback_response_entries[2];
extern u8 nico_house_entry_28_override_response[16];
extern u8 weapon_shop_gym_build_response[];
extern u8 weapon_shop_gym_build_skipped_response[];
extern u8 town_selector_27_default_response[];
extern u8 town_selector_27_alternate_response[];
extern u8 library_entry_flag_set_response[];
extern u8 library_pad24_response[];
extern u8 town_map_isaku_scene_pending_response[];
extern u8 town_map_isaku_scene_ok_response[];
extern ScenePositionEntry town_map_state_dependent_response_entries[];
extern u8 grandpa_variant_45_override_response[];
extern Lookup grandpa_house_event_cell_group_slots[][3];
extern ScenePositionEntry grandpa_house_three_override_response_entries[];
extern ScenePositionEntry grandpa_house_two_override_response_entries[];
extern char main_assert_format[16];
extern char main_source_file_name[16];
extern u8 status_flag_clear_response[];
extern u8 status_flag_set_response[];
extern s16 status_override_required_flags[];
extern ScenePositionEntry status_override_response_entries[];
extern u8 theater_position_flag_clear_response[];
extern u8 theater_position_flag_set_response[];
extern u8 town_map_no_free_slots_response[];
extern u8 town_map_square_alternate_response[];
extern ScenePositionEntry town_map_square_entry_response_entries[];
extern u8 town_map_square_fallback_response[];
extern ScenePositionEntry town_map_square_fallback_response_entries[];
extern const u8 sbs07_pad21_first_time_response[];
extern u8 nico_house_low_value_entry_11_response[];
extern u8 library_pad25_response[16];
extern u8 theater_out_of_region_response[];

struct SceneObjectSet;
void *select_response_with_two_overrides(struct SceneObjectSet *set, s32 unused_1, s32 person_id);

#endif
